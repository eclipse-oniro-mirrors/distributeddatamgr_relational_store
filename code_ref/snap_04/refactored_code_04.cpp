        LOG_WARN("open destFile failed errno %{public}d %{public}s", errno, SqliteUtils::Anonymous(destFile).c_str());
        return false;
    }
    dst << src.rdbuf();
    if (!dst) {
        LOG_WARN("write to destFile failed errno %{public}d %{public}s",
            errno, SqliteUtils::Anonymous(destFile).c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, errno,
            "", "CopyFile write to destFile failed"));
    }
    src.close();
    dst.close();
    return true;
}

// This function only serves as an ENOSPC pre-check, not space reservation.
// The subsequent CopyFile opens dest with O_TRUNC (ofstream default), which truncates
// and releases the pre-allocated blocks. Do NOT relax CopyFile failure checks based on
// the assumption that space is reserved here.
bool SqliteUtils::AllocateFileSpace(const std::string &filePath, int64_t length, mode_t mode)
{
    if (length <= 0) {
        LOG_WARN("invalid length %{public}" PRId64 "%{public}s", length, Anonymous(filePath).c_str());
        return false;
    }
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT, mode);
    if (fd < 0) {
        LOG_WARN("open for fallocate failed errno %{public}d %{public}s", errno, Anonymous(filePath).c_str());
        return false;
    }
    uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
    fdsan_exchange_owner_tag(fd, 0, tag);
    int ret = fallocate(fd, 0, 0, static_cast<off_t>(length));
    fdsan_close_with_tag(fd, tag);
    fd = -1;
    if (ret != 0) {
        LOG_WARN("fallocate failed ret %{public}d errno %{public}d %{public}s", ret, errno,
            Anonymous(filePath).c_str());
        SqliteUtils::DeleteFile(filePath);
        return false;
    }
    return true;
}

std::string SqliteUtils::RemoveSuffix(const std::string &name)
{
    std::string suffix(".db");
    auto pos = name.rfind(suffix);
    if (pos == std::string::npos || pos < name.length() - suffix.length()) {
        return name;
    }
    return { name, 0, pos };
}

size_t SqliteUtils::DeleteFolder(const std::string &folderPath, bool removeSelf)
{
    auto [count, ec] = RdbFileSystem::RemoveAll(folderPath, removeSelf);
    auto errorCount = static_cast<std::uintmax_t>(-1);
    if (count == errorCount) {
        LOG_WARN("remove folder, %{public}d, %{public}s", ec, Anonymous(folderPath).c_str());
        count = 0;
    }
    return count;
}

size_t SqliteUtils::GetFileCount(const std::string &folderPath)
{
    struct stat fileStat;
    if (stat(folderPath.c_str(), &fileStat) != 0) {
        LOG_WARN("path is invalid, %{public}s", Anonymous(folderPath).c_str());
        return 0;
    }
    if (!S_ISDIR(fileStat.st_mode)) {
        LOG_WARN("path is not a folder, %{public}s", Anonymous(folderPath).c_str());
        return 0;
    }

    auto entries = RdbFileSystem::GetEntries(folderPath);
    return entries.size();
}

bool SqliteUtils::IsKeyword(const std::string &word)
{
    return IsMatchKeyword(SQL_KEYWORD, sizeof(SQL_KEYWORD) / sizeof(char *), StrToUpper(word).c_str()) ||
           IsMatchKeyword(WHILE_KEYWORDS, sizeof(WHILE_KEYWORDS) / sizeof(char *), StrToUpper(word).c_str());
}

std::string SqliteUtils::GetAnonymousName(const std::string &fileName)
{
    if (fileName.empty()) {
        return "";
    }

    if (fileName.length() <= HEAD_SIZE) {
        return fileName.substr(0, 1) + "**";
    }

    if (fileName.length() < MIN_SIZE) {
        return (fileName.substr(0, HEAD_SIZE) + REPLACE_CHAIN);
    }

    return (fileName.substr(0, HEAD_SIZE) + REPLACE_CHAIN + fileName.substr(fileName.length() - END_SIZE, END_SIZE));
}

std::string SqliteUtils::AnonymousDigits(const std::string &digits, bool fullyAnonymize)
{
    std::string::size_type digitsNum = digits.size();
    if (digitsNum < CONTINUOUS_DIGITS_MINI_SIZE) {
        return fullyAnonymize ? REPLACE_CHAIN : digits;
    }
    std::string::size_type endDigitsNum = 4;
    std::string::size_type shortEndDigitsNum = 3;
    std::string name = digits;
    std::string last = "";
    if (digitsNum == CONTINUOUS_DIGITS_MINI_SIZE) {
        last = name.substr(name.size() - shortEndDigitsNum);
    } else {
        last = name.substr(name.size() - endDigitsNum);
    }
    return REPLACE_CHAIN + last;
}

std::string ByteAnonymous(const std::string &input)
{
    std::string output;
    bool maskCurrent = false;
    for (unsigned char byte : input) {
        if (byte > MAX_PRINTABLE_BYTE) {
            if (!maskCurrent) {
                output += "***";
                maskCurrent = true;
            }
        } else {
            output.push_back(static_cast<char>(byte));
            maskCurrent = false;
        }
    }
    return output;
}

std::string SqliteUtils::SqlAnonymous(const std::string &sql)
{
    std::ostringstream result;
    std::regex idRegex(R"(\b[a-zA-Z0-9_]+\b)");
    auto begin = std::sregex_iterator(sql.begin(), sql.end(), idRegex);
    auto end = std::sregex_iterator();
    bool fullyAnonymizeFollowingDigits = false;

    size_t lastPos = 0;
    for (auto it = begin; it != end; ++it) {
        std::smatch match = *it;
        std::string word = match.str();
        size_t pos = static_cast<size_t>(match.position());

        result << ByteAnonymous(sql.substr(lastPos, pos - lastPos));

        lastPos = pos + word.length();
        if (IsKeyword(word)) {
            result << std::move(word);
            fullyAnonymizeFollowingDigits = false;
        } else if (std::regex_match(word, std::regex(R"(\b[0-9a-fA-F]+\b)"))) {
            result << AnonymousDigits(word, fullyAnonymizeFollowingDigits);
            fullyAnonymizeFollowingDigits = true;
        } else {
            result << GetAnonymousName(word);
            fullyAnonymizeFollowingDigits = false;
        }
    }

    result << ByteAnonymous(sql.substr(lastPos));
    return result.str();
}

std::string SqliteUtils::Anonymous(const std::string &srcFile)
{
    auto pre = srcFile.find("/");
    auto end = srcFile.rfind("/");
    if (pre == std::string::npos || end - pre < FILE_PATH_MINI_SIZE) {
        return GetAnonymousName(srcFile);
    }
    auto path = srcFile.substr(pre, end - pre);
    auto area = path.find("/el");
    if (area == std::string::npos || area + AREA_MINI_SIZE > path.size()) {
        path = "";
    } else if (area + AREA_OFFSET_SIZE < path.size()) {
        path = path.substr(area, AREA_MINI_SIZE) + "/***";
    } else {
        path = path.substr(area, AREA_MINI_SIZE);
    }
    std::string fileName = srcFile.substr(end + 1); // rdb file name
    fileName = GetAnonymousName(fileName);
    return srcFile.substr(0, pre + PRE_OFFSET_SIZE) + "***" + path + "/" + fileName;
}

std::string SqliteUtils::GetArea(const std::string &srcFile)
{
    size_t start = srcFile.find("/el");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = srcFile.find("/", start + 1);
    if (end != std::string::npos) {
        return srcFile.substr(start + 1, end - start - 1);
    }
    return "";
}

ssize_t SqliteUtils::GetFileSize(const std::string &fileName)
{
    struct stat fileStat;
    if (fileName.empty() || stat(fileName.c_str(), &fileStat) < 0) {
        if (errno != ENOENT) {
            LOG_ERROR("failed, errno: %{public}d, fileName:%{public}s", errno, Anonymous(fileName).c_str());
        }
        return 0;
    }

    return fileStat.st_size;
}

bool SqliteUtils::IsSlaveDbName(const std::string &fileName)
{
    std::string slaveSuffix("_slave.db");
    if (fileName.size() < slaveSuffix.size()) {
        return false;
    }
    size_t pos = fileName.rfind(slaveSuffix);
    return (pos != std::string::npos) && (pos == fileName.size() - slaveSuffix.size());
}

std::string SqliteUtils::GetSlavePath(const std::string &name)
{
    auto pos = name.rfind(DB_SUFFIX);
    if (pos == std::string::npos || pos < name.length() - std::string(DB_SUFFIX).length()) {
        return name + SLAVE_SUFFIX;
    }
    return name.substr(0, pos) + SLAVE_SUFFIX;
}

std::string SqliteUtils::GetSlavePath(const RdbStoreConfig &config)
{
    const auto &custom = config.GetReplicaPath();
    if (custom.empty()) {
        return GetSlavePath(config.GetPath());
    }
    std::string dir = custom;
    while (dir.length() > 1 && dir.back() == '/') {
        dir.pop_back();
    }
    return dir + '/' + GetSlavePath(config.GetName());
}

std::string SqliteUtils::GetBinlogFolderPath(const std::string &dbPath)
{
    return dbPath + BINLOG_FOLDER_SUFFIX;
}

std::string SqliteUtils::GetBinlogFolderPath(const RdbStoreConfig &config)
{
    const auto &custom = config.GetReplicaPath();
    if (custom.empty()) {
        return GetBinlogFolderPath(config.GetPath());
    }
    std::string dir = custom;
    while (dir.length() > 1 && dir.back() == '/') {
        dir.pop_back();
    }
    return dir + '/' + StringUtils::ExtractFileName(config.GetPath()) + BINLOG_FOLDER_SUFFIX;
}

bool SqliteUtils::IsValidReplicaPath(const std::string &replicaPath)
{
    if (replicaPath.empty()) {
        return true;
    }
    if (replicaPath.front() != '/') {
        LOG_WARN("replicaPath is not absolute:%{public}s", Anonymous(replicaPath).c_str());
        return false;
    }
    if (replicaPath.find(INVALID_PATH_PART) != std::string::npos) {
        LOG_WARN("replicaPath contains path traversal part:%{public}s", Anonymous(replicaPath).c_str());
        return false;
    }
    struct stat dirStat;
    if (stat(replicaPath.c_str(), &dirStat) != 0) {
        LOG_WARN("replicaPath dir not exist:%{public}s, errno:%{public}d", Anonymous(replicaPath).c_str(), errno);
        return false;
    }
    if (!S_ISDIR(dirStat.st_mode)) {
        LOG_WARN("replicaPath is not a directory:%{public}s", Anonymous(replicaPath).c_str());
        return false;
    }
    return true;
}

bool SqliteUtils::IsMigrationAllowed(const RdbStoreConfig &config)
{
    return config.GetHaMode() != HAMode::SINGLE && !config.IsReadOnly() && !config.IsMemoryRdb() &&
        !config.GetReplicaPath().empty() && IsValidReplicaPath(config.GetReplicaPath());
}

bool SqliteUtils::NeedMigrateReplica(const RdbStoreConfig &config)
{
    std::string defaultReplica = GetSlavePath(config.GetPath());
    return defaultReplica != GetSlavePath(config) && access(defaultReplica.c_str(), F_OK) == 0 &&
        access(GetSlavePath(config).c_str(), F_OK) != 0;
}

bool SqliteUtils::NeedMigrateBinlog(const RdbStoreConfig &config)
{
    if (!IsSupportBinlog(config)) {
        return false;
    }
    std::string defaultBinlog = GetBinlogFolderPath(config.GetPath());
    return defaultBinlog != GetBinlogFolderPath(config) && access(defaultBinlog.c_str(), F_OK) == 0;
}

bool SqliteUtils::NeedMigrateDefaultReplica(const RdbStoreConfig &config)
{
    return IsMigrationAllowed(config) && (NeedMigrateReplica(config) || NeedMigrateBinlog(config));
}

std::string SqliteUtils::GetMasterBackupPath(const std::string &name)
{
    std::string suffix(".db");
    std::string slaveSuffix("_master_corrupted.db");
    auto pos = name.rfind(suffix);
    if (pos == std::string::npos || pos < name.length() - suffix.length()) {
        return name + slaveSuffix;
    }
    return name.substr(0, pos) + slaveSuffix;
}

const char *SqliteUtils::HmacAlgoDescription(int32_t hmacAlgo)
{
    HmacAlgo hmacEnum = static_cast<HmacAlgo>(hmacAlgo);
    switch (hmacEnum) {
        case HmacAlgo::SHA1:
            return "sha1";
        case HmacAlgo::SHA256:
            return "sha256";
        case HmacAlgo::SHA512:
            return "sha512";
        default:
            return "sha256";
    }
}

const char *SqliteUtils::KdfAlgoDescription(int32_t kdfAlgo)
{
    KdfAlgo kdfEnum = static_cast<KdfAlgo>(kdfAlgo);
    switch (kdfEnum) {
        case KdfAlgo::KDF_SHA1:
            return "kdf_sha1";
        case KdfAlgo::KDF_SHA256:
            return "kdf_sha256";
        case KdfAlgo::KDF_SHA512:
            return "kdf_sha512";
        default:
            return "kdf_sha256";
    }
}

const char *SqliteUtils::EncryptAlgoDescription(int32_t encryptAlgo)
{
    EncryptAlgo encryptEnum = static_cast<EncryptAlgo>(encryptAlgo);
    switch (encryptEnum) {
        case EncryptAlgo::AES_256_CBC:
            return "aes-256-cbc";
        case EncryptAlgo::AES_256_GCM:
        default:
            return "aes-256-gcm";
    }
}

int SqliteUtils::SetSlaveInvalid(const std::string &dbPath, SlaveInvalidReason reason)
{
    if (IsSlaveInvalid(dbPath)) {
        return E_OK;
    }
    std::string filePath = dbPath + SLAVE_FAILURE;
    std::ofstream src(filePath.c_str(), std::ios::binary | std::ios::trunc);
    if (!src.is_open()) {
        return E_ERROR;
    }
    int32_t idx = static_cast<int32_t>(reason);
    const char *reasonStr = (idx >= 0 && idx < static_cast<int32_t>(sizeof(SLAVE_INVALID_REASON_STR)
        / sizeof(SLAVE_INVALID_REASON_STR[0]))) ? SLAVE_INVALID_REASON_STR[idx] : "unknown";
    auto timeStr = RdbTimeUtils::GetCurSysTimeWithMs();
    src << timeStr << "\n" << reasonStr;
    src.close();
    LOG_WARN("set slave invalid:%{public}s, reason:%{public}s, time:%{public}s", Anonymous(dbPath).c_str(),
        reasonStr, timeStr.c_str());
    return E_OK;
}

int SqliteUtils::SetSlaveInvalid(const std::string &dbPath)
{
    return SetSlaveInvalid(dbPath, SlaveInvalidReason::OPEN_FAILED);
}

int SqliteUtils::SetSlaveInterrupted(const std::string &dbPath)
{
    if (IsSlaveInterrupted(dbPath)) {
        return E_OK;
    }
    std::ofstream src((dbPath + SLAVE_INTERRUPT).c_str(), std::ios::binary);
    if (src.is_open()) {
        src.close();
        return E_OK;
    }
    return E_ERROR;
}

bool SqliteUtils::IsSlaveInvalid(const std::string &dbPath)
{
    std::string filePath = dbPath + SLAVE_FAILURE;
    if (access(filePath.c_str(), F_OK) != 0) {
        return false;
    }
    std::string reasonStr = ReadSlaveInvalidReason(dbPath);
    LOG_WARN("slave is invalid:%{public}s, reason:%{public}s", Anonymous(dbPath).c_str(), reasonStr.c_str());
    return true;
}

bool SqliteUtils::IsSlaveInterrupted(const std::string &dbPath)
{
    return access((dbPath + SLAVE_INTERRUPT).c_str(), F_OK) == 0;
}

std::string SqliteUtils::ReadSlaveInvalidReason(const std::string &dbPath)
{
    std::string filePath = dbPath + SLAVE_FAILURE;
    if (access(filePath.c_str(), F_OK) != 0) {
        return "";
    }
    std::string timeStr;
    std::string reasonStr;
    std::ifstream file(filePath, std::ios::binary);
    if (file.is_open()) {
        std::getline(file, timeStr);
        std::getline(file, reasonStr);
    }
    return reasonStr;
}

uint32_t SqliteUtils::GetProcUmask()
{
    std::ifstream file("/proc/self/status", std::ios::binary);
    if (!file.is_open()) {
        return 0;
    }
    std::string line;
    while (std::getline(file, line)) {
        if (line.compare(0, UMASK_KEY_LEN, UMASK_KEY) == 0) {
            const char *start = line.c_str() + UMASK_KEY_LEN;
            const char *end = line.c_str() + line.size();
            while (start < end && (*start == '\t' || *start == ' ')) {
                start++;
            }
            unsigned int val = 0;
            auto [ptr, ec] = std::from_chars(start, end, val, OCTAL_BASE);
            if (ec == std::errc()) {
                return static_cast<uint32_t>(val);
            }
            break;
        }
    }
    return 0;
}

bool SqliteUtils::IsFileEmpty(const std::string &filePath)
{
    struct stat fileInfo;
    auto errCode = stat(filePath.c_str(), &fileInfo);
    if (errCode != 0) {
        return true;
    }
    return fileInfo.st_size == 0;
}

bool SqliteUtils::IsFilesEmpty(const std::vector<std::string> &filePaths)
{
    for (auto &filePath :filePaths) {
        if (!IsFileEmpty(filePath)) {
            LOG_ERROR("keyfiles is not empty");
            return false;
        }
    }
    return true;
}

int SqliteUtils::GetPageCountCallback(void *data, int argc, char **argv, char **azColName)
{
    int64_t *count = (int64_t *)data;
    if (argc > 0 && argv[0] != NULL) {
        char *endptr = nullptr;
        *count = static_cast<int64_t>(strtoll(argv[0], &endptr, 10)); // 10 means decimal
    }
    return 0;
}

ssize_t SqliteUtils::GetDecompressedSize(const std::string &dbPath)
{
    sqlite3 *dbHandle = nullptr;
    int errCode = sqlite3_open_v2(dbPath.c_str(), &dbHandle, SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (errCode != SQLITE_OK) {
        LOG_WARN("failed to open %{public}s to calculate size", Anonymous(dbPath).c_str());
        sqlite3_close_v2(dbHandle);
        return 0;
    }
    int64_t pageCount = 0;
    errCode = sqlite3_exec(dbHandle, "SELECT COUNT(1) FROM vfs_pages;", GetPageCountCallback, &pageCount, nullptr);
    sqlite3_close_v2(dbHandle);
    if (errCode != SQLITE_OK) {
        LOG_WARN("failed to get page count, %{public}s", Anonymous(dbPath).c_str());
        return 0;
    }
    // 4096 is the pageSize, which is 4K
    auto size = pageCount * 4096;
    if (size > SSIZE_MAX) {
        LOG_WARN("actual size overflow:%{public}" PRId64, size);
        return SSIZE_MAX;
    }
    return (ssize_t)size;
}

bool SqliteUtils::IsSlaveLarge(const std::string &dbPath)
{
    auto slavePath = GetSlavePath(dbPath);
    if (sqlite3_is_support_binlog(StringUtils::ExtractFileName(dbPath).c_str()) == SQLITE_OK) {
        auto size = GetDecompressedSize(slavePath);
        if (size > 0) {
            return size > SLAVE_ASYNC_REPAIR_CHECK_LIMIT;
        }
    }
    std::pair<int32_t, DistributedRdb::RdbDebugInfo> fileInfo = Stat(slavePath);
    if (fileInfo.first == E_OK) {
        return fileInfo.second.size_ > SLAVE_ASYNC_REPAIR_CHECK_LIMIT;
    }
    return false;
}

bool SqliteUtils::IsSupportBinlog(const RdbStoreConfig &config)
{
#if !defined(CROSS_PLATFORM)
    if (sqlite3_is_support_binlog == nullptr) {
        return false;
    }
    if (sqlite3_is_support_binlog(config.GetName().c_str()) != SQLITE_OK) {
        return false;
    }
    return !config.IsEncrypt() && !config.IsMemoryRdb();
#else
    return false;
#endif
}

int SqliteUtils::SetSlaveRestoring(const std::string &dbPath, bool isRestore)
{
    if (IsSlaveRestoring(dbPath)) {
        if (!isRestore) {
            std::remove((dbPath + SLAVE_RESTORE).c_str());
        }
        return E_OK;
    }
    std::ofstream src((dbPath + SLAVE_RESTORE).c_str(), std::ios::binary);
    if (src.is_open()) {
        src.close();
        return E_OK;
    }
    return E_ERROR;
}

bool SqliteUtils::IsSlaveRestoring(const std::string &dbPath)
{
    return access((dbPath + SLAVE_RESTORE).c_str(), F_OK) == 0;
}

void SqliteUtils::SetSlaveValid(const std::string &dbPath)
{
    std::remove((dbPath + SLAVE_INTERRUPT).c_str());
    std::remove((dbPath + SLAVE_FAILURE).c_str());
}

bool SqliteUtils::DeleteDirtyFiles(const std::string &backupFilePath)
{
    auto res = DeleteFile(backupFilePath);
    res = DeleteFile(backupFilePath + "-shm") && res;
    res = DeleteFile(backupFilePath + "-wal") && res;
    return res;
}

std::pair<int32_t, DistributedRdb::RdbDebugInfo> SqliteUtils::Stat(const std::string &path)
{
    DistributedRdb::RdbDebugInfo info;
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        return std::pair{ E_ERROR, info };
    }
    info.inode_ = fileStat.st_ino;
    info.oldInode_ = 0;
    info.atime_.sec_ = fileStat.st_atime;
    info.mtime_.sec_ = fileStat.st_mtime;
    info.ctime_.sec_ = fileStat.st_ctime;
#if !defined(CROSS_PLATFORM)
    info.atime_.nsec_ = fileStat.st_atim.tv_nsec;
    info.mtime_.nsec_ = fileStat.st_mtim.tv_nsec;
    info.ctime_.nsec_ = fileStat.st_ctim.tv_nsec;
#endif
    info.size_ = fileStat.st_size;
    info.dev_ = fileStat.st_dev;
    info.mode_ = fileStat.st_mode;
    info.uid_ = fileStat.st_uid;
    info.gid_ = fileStat.st_gid;
    return std::pair{ E_OK, info };
}

RdbBinlogInfo SqliteUtils::CaptureBinlogInfo(const RdbStoreConfig &config)
{
    RdbBinlogInfo info{};
    std::string dir = GetBinlogFolderPath(config);
    std::string indexPath = dir + "/binlog_default.writeIndex";
    auto [statErr, st] = Stat(indexPath);
    if (statErr != E_OK) {
        return info;
    }
    info.exist = true;
    info.lastModifyTime = st.mtime_.sec_ * MSEC_PER_SEC + st.mtime_.nsec_ / NSEC_PER_MSEC;
    return info;
}

std::string SqliteUtils::ReadFileHeader(const std::string &filePath)
{
    constexpr int MAX_SIZE = 98;
    std::ifstream file(filePath, std::ios::binary);
    uint8_t data[MAX_SIZE] = {0};
    if (file.is_open()) {
        file.read(reinterpret_cast<char *>(data), MAX_SIZE);
        file.close();
    }
    std::stringstream ss;
    for (int i = 0; i < MAX_SIZE; i++) {
        ss << std::hex << std::setw(DISPLAY_BYTE) << std::setfill('0') << static_cast<int>(data[i]);
    }
    return "DB_HEAD:" + ss.str();
}

std::string SqliteUtils::GetFileStatInfo(const DebugInfo &debugInfo)
{
    std::stringstream oss;
    oss << " dev:0x" << std::hex << debugInfo.dev_ << " ino:0x" << std::hex << debugInfo.inode_;
    if (debugInfo.inode_ != debugInfo.oldInode_ && debugInfo.oldInode_ != 0) {
        oss << "<>0x" << std::hex << debugInfo.oldInode_;
    }
    oss << " " << GetModeInfo(debugInfo.mode_) << " size:" << std::dec << debugInfo.size_ << " uid:" << std::dec
        << debugInfo.uid_ << " gid:" << std::dec << debugInfo.gid_
        << " atim:" << RdbTimeUtils::GetTimeWithMs(debugInfo.atime_.sec_, debugInfo.atime_.nsec_)
        << " mtim:" << RdbTimeUtils::GetTimeWithMs(debugInfo.mtime_.sec_, debugInfo.mtime_.nsec_)
        << " ctim:" << RdbTimeUtils::GetTimeWithMs(debugInfo.ctime_.sec_, debugInfo.ctime_.nsec_);
    return oss.str();
}

bool SqliteUtils::CleanFileContent(const std::string &filePath)
{
    struct stat fileStat;
    if (stat(filePath.c_str(), &fileStat) != 0) {
        return false;
    }
    if (fileStat.st_size < FILE_MAX_SIZE) {
        return false;
    }
    return DeleteFile(filePath);
}

void SqliteUtils::WriteSqlToFile(const std::string &comparePath, const std::string &sql)
{
    int fd = open(comparePath.c_str(), O_RDWR | O_CREAT, 0660);
    if (fd == -1) {
        LOG_ERROR("open file failed errno %{public}d %{public}s", errno, Anonymous(comparePath).c_str());
        return;
    }
    uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
    fdsan_exchange_owner_tag(fd, 0, tag);
    if (flock(fd, LOCK_EX) == -1) {
        LOG_ERROR("Failed to lock file errno %{public}d %{public}s", errno, Anonymous(comparePath).c_str());
        fdsan_close_with_tag(fd, tag);
        return;
    }
    std::ofstream outFile(comparePath, std::ios::app);
    if (!outFile) {
        flock(fd, LOCK_UN);
        fdsan_close_with_tag(fd, tag);
        return;
    }

    outFile << sql << "\n";
    outFile.close();
    if (flock(fd, LOCK_UN) == -1) {
        LOG_ERROR("Failed to unlock file errno %{public}d %{public}s", errno, Anonymous(comparePath).c_str());
    }
    fdsan_close_with_tag(fd, tag);
}

std::string SqliteUtils::GetErrInfoFromMsg(const std::string &message, const std::string &errStr)
{
    size_t startPos = message.find(errStr);
    std::string result;
    if (startPos != std::string::npos) {
        startPos += errStr.length();
        size_t endPos = message.length();
        result = message.substr(startPos, endPos - startPos);
    }
    return result;
}

ErrMsgState SqliteUtils::CompareTableFileContent(
    const std::string &dbPath, const std::string &bundleName, const std::string &tableName)
{
    ErrMsgState state;
    std::string compareFilePath = dbPath + "-compare";
    std::ifstream file(compareFilePath.c_str());
    if (!file.is_open()) {
        LOG_ERROR("compare File open failed errno %{public}d %{public}s", errno, Anonymous(compareFilePath).c_str());
        return state;
    }

    std::string line;
    while (getline(file, line)) {
        std::string target = line;
        if (target.find(tableName) == std::string::npos) {
            continue;
        }
        std::transform(target.begin(), target.end(), target.begin(), ::toupper);
        if (target.substr(0, PREFIX_LENGTH) == "CRE") {
            state.isCreated = true;
            state.isDeleted = false;
            state.isRenamed = false;
        } else if (target.substr(0, PREFIX_LENGTH) == "DRO") {
            state.isDeleted = true;
            state.isRenamed = false;
        } else if (target.substr(0, PREFIX_LENGTH) == "ALT" && target.find("RENAME") != std::string::npos) {
            state.isDeleted = false;
            state.isRenamed = true;
        }
    }
    file.close();
    return state;
}

ErrMsgState SqliteUtils::CompareColumnFileContent(
    const std::string &dbPath, const std::string &bundleName, const std::string &columnName)
{
    ErrMsgState state;
    std::string compareFilePath = dbPath + "-compare";
    std::ifstream file(compareFilePath.c_str());
    if (!file.is_open()) {
        LOG_ERROR("compare File open failed errno %{public}d %{public}s", errno, Anonymous(compareFilePath).c_str());
        return state;
    }

    std::string line;
    while (getline(file, line)) {
        std::string target = line;
        if (target.find(columnName) == std::string::npos) {
            continue;
        }
        std::transform(target.begin(), target.end(), target.begin(), ::toupper);
        if (target.substr(0, PREFIX_LENGTH) == "CRE" || (
            target.substr(0, PREFIX_LENGTH) == "ALT" && target.find("ADD") != std::string::npos)) {
            state.isCreated = true;
            state.isDeleted = false;
            state.isRenamed = false;
        } else if (target.substr(0, PREFIX_LENGTH) == "ALT" && target.find("DROP") != std::string::npos) {
            state.isDeleted = true;
            state.isRenamed = false;
        } else if (target.substr(0, PREFIX_LENGTH) == "ALT" && target.find("RENAME") != std::string::npos) {
            state.isDeleted = false;
            state.isRenamed = true;
        }
    }
    file.close();
    return state;
}

std::string SqliteUtils::FormatDebugInfo(const std::map<std::string, DebugInfo> &debugs, const std::string &header)
{
    if (debugs.empty()) {
        return "";
    }
    std::string appendix = header;
    for (auto &[name, debugInfo] : debugs) {
        appendix += "\n" + name + " :" + GetFileStatInfo(debugInfo);
    }
    return appendix;
}

std::string SqliteUtils::FormatDebugInfoBrief(const std::map<std::string, DebugInfo> &debugs,
    const std::string &header)
{
    if (debugs.empty()) {
        return "";
    }
    std::stringstream oss;
    oss << header << ":";
    for (auto &[name, debugInfo] : debugs) {
        oss << "<" << name << ",0x" << std::hex << debugInfo.inode_ << "," << std::dec << debugInfo.size_ << ","
            << debugInfo.gid_ << "," << debugInfo.uid_ << "," << std::oct << debugInfo.mode_ << ","
            << std::dec << debugInfo.atime_.sec_ << "," << debugInfo.mtime_.sec_ << "," << debugInfo.ctime_.sec_
            << ">";
    }
    return oss.str();
}
std::string SqliteUtils::FormatDfxInfo(const DfxInfo &dfxInfo)
{
    std::stringstream oss;
    oss << "LastOpen:" << dfxInfo.lastOpenTime_ << "," << "CUR_USER:" << dfxInfo.curUserId_
        << ",UID:" << dfxInfo.procUid_ << ",GID:" << dfxInfo.procGid_
        << ",UMASK:" << std::oct << dfxInfo.procUmask_ << std::dec
        << ",SLV_INTR:" << dfxInfo.slaveInterrupted_
        << ",SLV_REASON:" << dfxInfo.slaveInvalidReason_
        << ",MS_DIFF:" << dfxInfo.masterSlaveDiff_;
    return oss.str();
}

std::string SqliteUtils::GetModeInfo(uint32_t st_mode)
{
    std::ostringstream oss;
    const uint32_t permission = 0777;
    oss << "mode:";
    if (S_ISDIR(st_mode))
        oss << 'd';
    else
        oss << '-';

    oss << std::setw(PREFIX_LENGTH) << std::setfill('0') << std::oct << (st_mode & permission);

    return oss.str();
}

std::string SqliteUtils::GetParentModes(const std::string &path, int pathDepth)
{
    std::vector<std::pair<std::string, std::string>> dirModes;
    std::string currentPath = path;

    for (int i = 0; i < pathDepth; ++i) {
        currentPath = StringUtils::GetParentPath(currentPath);
        if (currentPath == "/" || currentPath.empty()) {
            break;
        }

        std::string dirName = StringUtils::ExtractFileName(currentPath);
        struct stat st {};
        dirModes.emplace_back(dirName, (stat(currentPath.c_str(), &st) == 0) ? GetModeInfo(st.st_mode) : "access_fail");
    }
    std::string result;
    for (auto it = dirModes.rbegin(); it != dirModes.rend(); ++it) {
        if (!result.empty()) {
            result += " <- ";
        }
        result += (it->first.size() > PREFIX_LENGTH ? it->first.substr(0, PREFIX_LENGTH) + "***" : it->first) + ":" +
                  it->second;
    }
    return result.empty() ? "no_parent" : result;
}

std::pair<std::string, std::string> SqliteUtils::DiagnoseAccessFailure(const std::string &path)
{
    // Walk from root to leaf, find the first segment where current process can't access
    size_t pos = 0;
    while (pos != std::string::npos) {
        size_t nextPos = path.find('/', pos + 1);
        std::string segment = (nextPos != std::string::npos) ? path.substr(0, nextPos) : path;
        pos = nextPos;
        if (segment.empty()) {
            continue;
        }
        struct stat st {};
        if (stat(segment.c_str(), &st) != 0) {
            return { segment, "mode=0, acl_gid_exec=0" };
        }
        // Directory: check traverse permission (X_OK); File: check read/write permission (R_OK | W_OK)
        int checkMode = S_ISDIR(st.st_mode) ? X_OK : (R_OK | W_OK);
        if (access(segment.c_str(), checkMode) == 0) {
            continue; // can access, no problem
        }
        bool hasAcl = HasAccessAcl(segment, static_cast<int32_t>(GetGid()));
        return { segment, SqliteUtils::GetModeInfo(st.st_mode) + ", acl_gid_exec=" + std::to_string(hasAcl) };
    }
    return {};
}

bool SqliteUtils::IsUseAsyncRestore(const RdbStoreConfig &config, const std::string &newPath,
    const std::string &backupPath)
{
    if (config.GetPath() == backupPath || newPath == backupPath ||
        config.GetDBType() == DB_VECTOR || config.GetHaMode() == HAMode::SINGLE ||
        !SqliteUtils::IsSlaveDbName(backupPath) || !SqliteUtils::IsSlaveLarge(config.GetPath())) {
        return false;
    }
    return true;
}

bool SqliteUtils::IsBinlogRetryableLockError(int32_t errCode)
{
    if (errCode < 0) {
        return false;
    }
    uint32_t code = static_cast<uint32_t>(errCode);
    int32_t scene = static_cast<int32_t>(code >> BINLOG_ERR_CAT_BITS) & 0xFFFF;
    bool isLock = (code & 0xFFFF) == BINLOG_ERR_CAT_LOCK;
    return isLock && (scene == BinlogErrScene::BINLOG_ERR_SCENE_REPLAY ||
        scene == BinlogErrScene::BINLOG_ERR_SCENE_SEARCH);
}

SqliteUtils::SlaveInvalidReason SqliteUtils::MapBinlogErrToSlaveReason(int32_t errCode)
{
    int cat = static_cast<int>(static_cast<uint32_t>(errCode) & 0xFFFF);
    switch (cat) {
        case BINLOG_ERR_CAT_CORRUPT:
            return SlaveInvalidReason::BINLOG_CORRUPT;
        case BINLOG_ERR_CAT_IO:
        case BINLOG_ERR_CAT_NOMEM:
        case BINLOG_ERR_CAT_FULL:
            return SlaveInvalidReason::SYSTEM_RESOURCE_ERR;
        case BINLOG_ERR_CAT_EXEC:
            return SlaveInvalidReason::BINLOG_EXEC_FAILED;
        case BINLOG_ERR_CAT_LOCK:
            return SlaveInvalidReason::BINLOG_BUSY;
        default:
            return SlaveInvalidReason::BINLOG_INTERNAL_ERR;
    }
}
} // namespace NativeRdb
} // namespace OHOS

/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "ConnectionPool"
#include "connection_pool.h"

#include <base_transaction.h>

#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <iterator>
#include <mutex>
#include <sstream>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "connection.h"
#include "logger.h"
#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_perfStat.h"
#include "rdb_sql_statistic.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;
using Conn = Connection;
using ConnPool = ConnectionPool;
using SharedConn = std::shared_ptr<Connection>;
using SharedConns = std::vector<std::shared_ptr<Connection>>;
using SqlStatistic = DistributedRdb::SqlStatistic;
using PerfStat = DistributedRdb::PerfStat;
using Reportor = RdbFaultHiViewReporter;
constexpr int32_t TRANSACTION_TIMEOUT(2);
constexpr int64_t WAIT_TIME = 2;
constexpr int32_t RESTORE_BUSY_RETRY_TIMES = 3;
constexpr uint32_t RESTORE_BUSY_RETRY_INTERVAL_MS = 500;

TmpFileGuard::TmpFileGuard(const std::string &path) : path_(path) {}

TmpFileGuard::~TmpFileGuard()
{
    if (access(path_.c_str(), F_OK) == 0) {
        SqliteUtils::DeleteFile(path_);
    }
}

std::shared_ptr<ConnPool> ConnPool::Create(
    std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &config, int &errCode)
{
    std::shared_ptr<ConnPool> pool(new (std::nothrow) ConnPool(configHolder, config));
    if (pool == nullptr) {
        LOG_ERROR("ConnPool::Create new failed, pool is nullptr.");
        errCode = E_ERROR;
        return nullptr;
    }
    CleanRestoreTempFile(config.GetPath());
    std::shared_ptr<Connection> conn;
    for (uint32_t retry = 0; retry < ITERS_COUNT; ++retry) {
        std::tie(errCode, conn) = pool->Init();
        if (errCode != E_SQLITE_CORRUPT) {
            break;
        }
        config.SetIter(ITER_V1);
    }
    std::string dbPath;
    (void)SqliteGlobalConfig::GetDbPath(config, dbPath);
    LOG_WARN("code:%{public}d app[%{public}s:%{public}s] area[%{public}s] "
             "cfg[%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}d]"
             "%{public}s, pathSize:%{public}zu",
        errCode, config.GetBundleName().c_str(), config.GetModuleName().c_str(),
        SqliteUtils::GetArea(dbPath).c_str(), config.GetDBType(), config.GetHaMode(), config.IsEncrypt(),
        config.GetArea(), config.GetSecurityLevel(), config.GetRoleType(), config.IsReadOnly(), config.IsSearchable(),
        SqliteUtils::FormatDebugInfoBrief(Connection::Collect(config),
        SqliteUtils::Anonymous(config.GetName())).c_str(), dbPath.size());
    return errCode == E_OK ? pool : nullptr;
}

std::pair<RebuiltType, std::shared_ptr<ConnectionPool>> ConnPool::HandleDataCorruption(
    std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &storeConfig, int &errCode)
{
    std::pair<RebuiltType, std::shared_ptr<ConnectionPool>> result;
    auto &[rebuiltType, pool] = result;

    int repairErrCode = Connection::Repair(storeConfig);
    if (repairErrCode == E_OK) {
        rebuiltType = RebuiltType::REPAIRED;
    } else if (storeConfig.GetAllowRebuild()) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CURD, E_DFX_REBUILD, storeConfig,
            "Rebuild", true));
        Connection::Delete(storeConfig);
        rebuiltType = RebuiltType::REBUILT;
    } else if (storeConfig.IsEncrypt() && errCode == E_INVALID_SECRET_KEY) {
        return result;
    } else {
        errCode = E_SQLITE_CORRUPT;
        return result;
    }
    pool = Create(configHolder, storeConfig, errCode);
    if (errCode != E_OK) {
        LOG_WARN("failed, type %{public}d db %{public}s encrypt %{public}d error %{public}d errno %{public}d",
            static_cast<uint32_t>(rebuiltType), SqliteUtils::Anonymous(storeConfig.GetName()).c_str(),
            storeConfig.IsEncrypt(), errCode, errno);
    } else {
        Reportor::ReportRestore(Reportor::Create(storeConfig, E_OK, "RestoreType:Rebuild", false), false);
    }

    return result;
}

ConnPool::ConnectionPool(std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &storeConfig)
    : configHolder_(configHolder),
      config_(storeConfig),
      attachConfig_(storeConfig),
      writers_(),
      readers_(),
      transactionStack_(),
      transactionUsed_(false)
{
    attachConfig_.SetJournalMode(JournalMode::MODE_TRUNCATE);
    trans_.right_ = Container::MIN_TRANS_ID;
    trans_.left_ = trans_.right_;
    clearActuator_ = std::make_shared<DelayActuator>(FIRST_DELAY_INTERVAL, MIN_EXECUTE_INTERVAL, MAX_EXECUTE_INTERVAL);
    clearActuator_->SetExecutorPool(TaskExecutor::GetInstance().GetExecutor());
}

std::pair<int32_t, std::shared_ptr<Connection>> ConnPool::Init(bool isAttach, bool needWriter)
{
    const RdbStoreConfig &config = isAttach ? attachConfig_ : config_;
    std::pair<int32_t, std::shared_ptr<Connection>> result;
    auto &[errCode, conn] = result;
    errCode = config.Initialize();
    if (errCode != E_OK) {
        return result;
    }

    if ((config.GetRoleType() == OWNER || config.GetRoleType() == VISITOR_WRITE) && !config.IsReadOnly()) {
        // write connect count is 1
        std::shared_ptr<ConnPool::ConnNode> node;
        auto create = [this, isAttach]() {
            const RdbStoreConfig &config = isAttach ? attachConfig_ : config_;
            return Connection::Create(config, true);
        };
        std::tie(errCode, node) = writers_.Initialize(create, 1, config.GetWriteTime(), true, needWriter);
        conn = Convert2AutoConn(node);
        if (errCode != E_OK) {
            return result;
        }
        trans_.InitMembers(create, MAX_TRANS, config.GetTransactionTime(), false);
    }
    temps_.InitMembers(nullptr, 0, config.GetWriteTime(), true);
    isAttach_ = isAttach;
    maxReader_ = GetMaxReaders(config);
    // max read connect count is 64
    if (maxReader_ > 64) {
        return { E_ARGS_READ_CON_OVERLOAD, nullptr };
    }
    auto [ret, node] = readers_.Initialize(
        [this, isAttach]() {
            const RdbStoreConfig &config = isAttach ? attachConfig_ : config_;
            return Connection::Create(config, false);
        },
        maxReader_, config.GetReadTime(), maxReader_ == 0);
    errCode = ret;
    clearActuator_->SetTask([pool = weak_from_this()]() {
        auto realPool = pool.lock();
        if (realPool != nullptr) {
            realPool->ClearCache();
        }
    });
    return result;
}

ConnPool::~ConnectionPool()
{
    clearActuator_ = nullptr;
    CloseAllConnections();
}

int32_t ConnPool::GetMaxReaders(const RdbStoreConfig &config)
{
    if (config.GetStorageMode() != StorageMode::MODE_MEMORY &&
        config.GetJournalMode() == RdbStoreConfig::GetJournalModeValue(JournalMode::MODE_WAL)) {
        return config.GetReadConSize();
    } else {
        return 0;
    }
}

std::shared_ptr<Connection> ConnPool::Convert2AutoConn(std::shared_ptr<ConnNode> node, bool isTrans)
{
    if (node == nullptr) {
        return nullptr;
    }

    auto conn = node->GetConnect();
    if (conn == nullptr) {
        return nullptr;
    }
    conn->VerifyAndRegisterHook(config_);
    if (isTrans) {
        transCount_++;
    }
    return std::shared_ptr<Connection>(conn.get(), [pool = weak_from_this(), node, isTrans](auto *) mutable {
        auto realPool = pool.lock();
        if (realPool == nullptr) {
            return;
        }
        realPool->ReleaseNode(node, isTrans);
        if (isTrans) {
            realPool->transCount_--;
        }
        node = nullptr;
    });
}

void ConnPool::DelayClearTrans()
{
    auto pool = TaskExecutor::GetInstance().GetExecutor();
    if (pool == nullptr) {
        LOG_ERROR("pool is nullptr.");
        return;
    }
    pool->Schedule(TRANS_CLEAR_INTERVAL, [pool = weak_from_this()]() {
        auto realPool = pool.lock();
        if (realPool == nullptr) {
            return;
        }
        realPool->trans_.ClearUnusedTrans(realPool);
    });
}

void ConnPool::ClearCache()
{
    auto writeNode = AcquireById(false, START_NODE_ID);
    if (writeNode != nullptr) {
        writeNode->ClearCache(true);
        writeNode = nullptr;
    }
    auto readNode = AcquireById(true, START_NODE_ID);
    while (readNode != nullptr) {
        readNode->ClearCache(true);
        readNode = AcquireById(true, readNode->GetId());
    }
}

void ConnPool::CloseAllConnections()
{
    writers_.Clear();
    readers_.Clear();
    trans_.Clear();
    temps_.Clear();
}

bool ConnPool::IsInTransaction()
{
    return isInTransaction_.load();
}

void ConnPool::SetInTransaction(bool isInTransaction)
{
    isInTransaction_.store(isInTransaction);
}

void ConnectionPool::Interrupt(uint32_t type)
{
    if ((type & READ) != 0) {
        readers_.Interrupt();
    }
    if ((type & WRITE) != 0) {
        writers_.Interrupt();
    }
    if ((type & TRANS) != 0) {
        trans_.Interrupt();
    }
    if ((type & TEMP) != 0) {
        temps_.Interrupt();
    }
}

std::pair<int32_t, ConnectionPool::SharedConn> ConnPool::CreateConn(bool isWriter, const RdbStoreConfig &config)
{
    auto [errCode, node] = temps_.Create(isWriter, config);
    if (node == nullptr) {
        return { errCode, nullptr };
    }
    auto holder = std::move(node);
    return { E_OK,
        std::shared_ptr<Connection>(holder->connect_.get(), [holder](Connection *) mutable { holder = nullptr; }) };
}

std::pair<int32_t, ConnectionPool::SharedConns> ConnPool::AcquireAndDisableTrans(
    std::chrono::milliseconds timeout)
{
    transEnable_ = false;               // block new trans conn creation
    auto [res, nodes] = trans_.AcquireAll(timeout);   // wait for all in-flight conns to return
    if (!res) {
        transEnable_ = true;                   // timeout: re-enable
        trans_.Dump("BACKUP NO TRANS", transCount_ + isInTransaction_);
        return { E_DATABASE_BUSY, {} };
    }
    SharedConns conns;
    for (auto &node : nodes) {
        // isTrans=true so that release goes through ReleaseTrans, which honors SetIsRecyclable(false)
        auto conn = Convert2AutoConn(node, true);
        if (conn != nullptr) {
            conns.push_back(conn);
        }
    }
    return { E_OK, std::move(conns) };
}

void ConnPool::EnableTrans()
{
    transEnable_ = true;
}

std::pair<int32_t, std::shared_ptr<Connection>> ConnPool::CreateTransConn(bool limited)
{
    PerfStat perfStat(config_.GetPath(), "", PerfStat::Step::STEP_WAIT);
    if (!transEnable_.load() || (transCount_.load() >= MAX_TRANS && limited)) {
        trans_.Dump("NO TRANS", transCount_ + isInTransaction_);
        writers_.Dump("NO TRANS WRITE", transCount_ + isInTransaction_);
        return { E_DATABASE_BUSY, nullptr };
    }
    if (trans_.Empty()) {
        DelayClearTrans();
    }
    auto [errCode, node] = trans_.Acquire(INVALID_TIME);
    return { errCode, Convert2AutoConn(node, true) };
}

std::shared_ptr<Conn> ConnPool::AcquireConnection(bool isReadOnly, std::chrono::milliseconds ms)
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_WAIT);
    PerfStat perfStat(config_.GetPath(), "", PerfStat::Step::STEP_WAIT);
    return Acquire(isReadOnly, ms);
}

std::pair<SharedConn, SharedConns> ConnPool::AcquireAll(std::chrono::milliseconds ms)
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_WAIT);
    PerfStat perfStat(config_.GetPath(), "", PerfStat::Step::STEP_WAIT);
    using namespace std::chrono;
    std::pair<SharedConn, SharedConns> result;
    auto &[writer, readers] = result;
    auto interval = ms;
    auto start = steady_clock::now();
    auto [res, writerNodes] = writers_.AcquireAll(interval);
    if (!res) {
        return {};
    }
    if (!writerNodes.empty()) {
        writer = Convert2AutoConn(writerNodes.front());
        if (writer == nullptr) {
            return {};
        }
    }

    auto usedTime = duration_cast<milliseconds>(steady_clock::now() - start);
    if (usedTime >= interval) {
        return {};
    }

    if (maxReader_ == 0) {
        return result;
    }

    int32_t readersErr;
    std::tie(readersErr, readers) = AcquireContainer(readers_, interval - usedTime);
    if (readersErr != E_OK) {
        return {};
    }

    usedTime = duration_cast<milliseconds>(steady_clock::now() - start);
    if (usedTime >= interval) {
        return {};
    }
    auto [transErr, trans] = AcquireContainer(trans_, interval - usedTime);
    if (transErr != E_OK) {
        return {};
    }
    return result;
}

std::pair<int32_t, SharedConns> ConnPool::AcquireContainer(Container &container, std::chrono::milliseconds remain)
{
    SharedConns conns;
    container.Disable();
    auto [res, nodes] = container.AcquireAll(remain);
    if (!res) {
        container.Enable();
        return { E_ERROR, {} };
    }
    for (auto &node : nodes) {
        auto conn = Convert2AutoConn(node);
        if (conn != nullptr) {
            conns.push_back(conn);
        }
    }
    return { E_OK, std::move(conns) };
}

std::shared_ptr<Conn> ConnPool::Acquire(bool isReadOnly, std::chrono::milliseconds ms)
{
    Container *container = (isReadOnly && maxReader_ != 0) ? &readers_ : &writers_;
    auto [errCode, node] = container->Acquire(ms);
    if (errCode != E_OK || node == nullptr) {
        const char *header = (isReadOnly && maxReader_ != 0) ? "readers_" : "writers_";
        container->Dump(header, transCount_ + isInTransaction_);
        return nullptr;
    }
    return Convert2AutoConn(node);
}

SharedConn ConnPool::AcquireRef(bool isReadOnly, std::chrono::milliseconds ms)
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_WAIT);
    PerfStat perfStat(config_.GetPath(), "", SqlStatistic::Step::STEP_WAIT);
    if (maxReader_ != 0) {
        return Acquire(isReadOnly, ms);
    }
    auto [errCode, node] = writers_.Acquire(ms);
    if (errCode != E_OK || node == nullptr) {
        writers_.Dump("writers_", transCount_ + isInTransaction_);
        return nullptr;
    }
    auto conn = node->connect_;
    writers_.Release(node);
    return std::shared_ptr<Connection>(conn.get(), [pool = weak_from_this(), conn](Connection *) {
        auto realPool = pool.lock();
        if (realPool == nullptr) {
            return;
        }
        realPool->writers_.cond_.notify_all();
    });
}

void ConnPool::ReleaseNode(std::shared_ptr<ConnNode> node, bool isTrans)
{
    if (node == nullptr) {
        return;
    }

    auto now = steady_clock::now();
    auto timeout = now > (failedTime_.load() + minutes(CHECK_POINT_INTERVAL)) || now < failedTime_.load() ||
                   failedTime_.load() == steady_clock::time_point();
    auto transCount = transCount_ + isInTransaction_;
    auto remainCount = isTrans ? transCount - 1 : transCount;
    auto errCode = node->Unused(remainCount, timeout);
    if (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
        writers_.Dump("WAL writers_", transCount);
        trans_.Dump("WAL trans_", transCount);
        readers_.Dump("WAL readers_", transCount);
    }
    if (node->IsWriter() && (errCode != E_INNER_WARNING && errCode != E_NOT_SUPPORT)) {
        failedTime_ = errCode != E_OK ? now : steady_clock::time_point();
    }

    if (isTrans) {
        trans_.ReleaseTrans(node);
    } else {
        auto &container = node->IsWriter() ? writers_ : readers_;
        container.Release(node);
        if (clearActuator_ != nullptr) {
            clearActuator_->Execute();
        }
    }
}

int ConnPool::AcquireTransaction()
{
    std::unique_lock<std::mutex> lock(transMutex_);
    if (transCondition_.wait_for(
        lock, std::chrono::seconds(TRANSACTION_TIMEOUT),
        [this] { return !transactionUsed_; })) {
        transactionUsed_ = true;
        return E_OK;
    }
    LOG_WARN("transactionUsed_ is %{public}d", transactionUsed_);
    return E_DATABASE_BUSY;
}

void ConnPool::ReleaseTransaction()
{
    {
        std::unique_lock<std::mutex> lock(transMutex_);
        transactionUsed_ = false;
    }
    transCondition_.notify_one();
}

int ConnPool::RestartConns()
{
    const RdbStoreConfig &config = isAttach_ ? attachConfig_ : config_;
    readers_.Clear();
    auto [errCode, node] = readers_.Initialize(
        [this]() {
            const RdbStoreConfig &config = isAttach_ ? attachConfig_ : config_;
            return Connection::Create(config, false);
        },
        maxReader_, config.GetReadTime(), maxReader_ == 0);
    trans_.Clear();
    trans_.InitMembers(
        [this]() {
            const RdbStoreConfig &config = isAttach_ ? attachConfig_ : config_;
            return Connection::Create(config, true);
        },
        MAX_TRANS, config.GetTransactionTime(), false);
    return errCode;
}

int ConnPool::ReopenConns()
{
    CloseAllConnections();
    auto initRes = Init();
    if (initRes.first != E_OK) {
        LOG_ERROR("Init fail, errCode:%{public}d", initRes.first);
        return initRes.first;
    }
    return E_OK;
}

/**
 * The database locale.
 */
int ConnPool::ConfigLocale(const std::string &localeStr)
{
    auto errCode = readers_.ConfigLocale(localeStr);
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = writers_.ConfigLocale(localeStr);
    if (errCode != E_OK) {
        return errCode;
    }
    return trans_.ConfigLocale(localeStr);
}

int32_t ConnPool::SetTokenizer(Tokenizer tokenizer)
{
    auto errCode = readers_.SetTokenizer(tokenizer);
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = writers_.SetTokenizer(tokenizer);
    if (errCode != E_OK) {
        return errCode;
    }
    return trans_.SetTokenizer(tokenizer);
}

/**
 * Rename the backed up database.
 */
int ConnPool::ChangeDbFileForRestore(const std::string &newPath, const std::string &backupPath,
    const std::vector<uint8_t> &newKey, std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore)
{
    if (!writers_.IsFull() || config_.GetPath() == backupPath || newPath == backupPath) {
        LOG_ERROR("Connection pool is busy now!");
        return E_ERROR;
    }
    if (config_.GetDBType() == DB_VECTOR) {
        CloseAllConnections();
        auto [retVal, conn] = Connection::Create(config_, false);
        if (retVal != E_OK) {
            LOG_ERROR("Create connection fail, errCode:%{public}d", retVal);
            return retVal;
        }

        retVal = conn->Restore(backupPath, newKey, slaveStatus, isForceRestore);
        if (retVal != E_OK) {
            LOG_ERROR("Restore failed, errCode:0x%{public}x", retVal);
            return retVal;
        }

        conn = nullptr;
        auto initRes = Init();
        if (initRes.first != E_OK) {
            LOG_ERROR("Init fail, errCode:%{public}d", initRes.first);
            return initRes.first;
        }
        return retVal;
    }
    return RestoreByDbSqliteType(newPath, backupPath, slaveStatus, isForceRestore);
}

namespace {
bool IsRestoreRetryCancelled(const std::shared_ptr<SlaveStatus> &slaveStatus)
{
    return *slaveStatus == SlaveStatus::BACKUP_INTERRUPT || *slaveStatus == SlaveStatus::DB_CLOSING;
}
} // namespace

int ConnPool::PrepareRestoreRetry(int32_t retryTimes, std::shared_ptr<SlaveStatus> slaveStatus)
{
    if (IsRestoreRetryCancelled(slaveStatus)) {
        LOG_INFO("restore retry cancelled or closing, retryTimes:%{public}d, status:%{public}d", retryTimes,
            static_cast<int>(*slaveStatus));
        return E_CANCEL;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(RESTORE_BUSY_RETRY_INTERVAL_MS));
    if (IsRestoreRetryCancelled(slaveStatus)) {
        LOG_INFO("restore retry cancelled or closing after wait, retryTimes:%{public}d, status:%{public}d", retryTimes,
            static_cast<int>(*slaveStatus));
        return E_CANCEL;
    }
    int err = ReopenConns();
    if (err == E_OK) {
        return E_OK;
    }
    LOG_WARN("restore retry reopen pool failed, retry directly, err:%{public}d, retryTimes:%{public}d, db:%{public}s",
        err, retryTimes, SqliteUtils::Anonymous(config_.GetPath()).c_str());
    err = ReopenConns();
    if (err != E_OK) {
        LOG_WARN("restore retry reopen pool failed twice, err:%{public}d, retryTimes:%{public}d, db:%{public}s", err,
            retryTimes, SqliteUtils::Anonymous(config_.GetPath()).c_str());
    }
    return err;
}

int ConnPool::RestoreByDbSqliteType(const std::string &newPath, const std::string &backupPath,
    std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore)
{
    if (!SqliteUtils::IsSlaveDbName(backupPath) || config_.GetHaMode() == HAMode::SINGLE) {
        return RestoreMasterDb(newPath, backupPath);
    }
    int rc = E_SQLITE_BUSY;
    for (int32_t retryTimes = 0; retryTimes <= RESTORE_BUSY_RETRY_TIMES; retryTimes++) {
        if (retryTimes > 0) {
            int err = PrepareRestoreRetry(retryTimes, slaveStatus);
            if (err == E_CANCEL || (err != E_OK && retryTimes == RESTORE_BUSY_RETRY_TIMES)) {
                return err;
            }
            if (err != E_OK) {
                LOG_WARN("restore retry reopen failed, enter next round, err:%{public}d, "
                         "retryTimes:%{public}d, db:%{public}s",
                    err, retryTimes, SqliteUtils::Anonymous(config_.GetPath()).c_str());
                continue;
            }
        }
        auto connection = AcquireConnection(false);
        if (connection == nullptr) {
            return E_DATABASE_BUSY;
        }
        rc = connection->Restore(backupPath, {}, slaveStatus, isForceRestore);
        if (rc != E_SQLITE_BUSY && rc != E_SQLITE_LOCKED) {
            return rc;
        }
        LOG_WARN("sync restore busy or locked, retryTimes:%{public}d, rc:%{public}d, db:%{public}s", retryTimes, rc,
            SqliteUtils::Anonymous(config_.GetPath()).c_str());
    }
    return rc;
}

void ConnPool::CleanRestoreTempFile(const std::string &dbPath)
{
    std::string tmpPath = dbPath + ".arkData_restore.tmp";
    if (access(tmpPath.c_str(), F_OK) == 0) {
        SqliteUtils::DeleteFile(tmpPath);
        LOG_WARN("clean leftover restore tmp, %{public}s", SqliteUtils::Anonymous(tmpPath).c_str());
        Reportor::ReportRAGFault("clean leftover restore tmp", "CleanRestoreTempFile",
            RdbFaultType::BUNDLE_NAME_COMMON, E_DFX_IS_DELETE, E_DFX_IS_DELETE);
    }
}

int ConnPool::ReopenRestoredDb()
{
    int32_t errCode = E_OK;
    std::shared_ptr<Connection> pool;
    for (uint32_t retry = 0; retry < ITERS_COUNT; ++retry) {
        std::tie(errCode, pool) = Init();
        if (errCode == E_OK) {
            break;
        }
        if (errCode != E_SQLITE_CORRUPT || !config_.IsEncrypt()) {
            break;
        }
        config_.SetIter(ITER_V1);
    }
    if (errCode != E_OK) {
        CloseAllConnections();
        Connection::Delete(config_);
        std::tie(errCode, pool) = Init();
        LOG_WARN("Restore failed! rebuild res:%{public}d, path:%{public}s.", errCode,
            SqliteUtils::Anonymous(config_.GetPath()).c_str());
    }
    return errCode;
}

bool ConnPool::TryRestoreByRename(const std::string &backupPath, const std::string &newPath)
{
    std::string tmpPath = newPath + ".arkData_restore.tmp";
    SqliteUtils::DeleteFile(tmpPath);
    auto backupSize = SqliteUtils::GetFileSize(backupPath);
    if (backupSize <= 0) {
        LOG_WARN("invalid backup size, fallback to copy, %{public}s", SqliteUtils::Anonymous(backupPath).c_str());
        return false;
    }
    TmpFileGuard guard(tmpPath);
    struct stat st;
    mode_t oldMode = (stat(newPath.c_str(), &st) == 0) ? (st.st_mode & 0777) : 0660;
    if (!SqliteUtils::AllocateFileSpace(tmpPath, backupSize, oldMode)) {
        return false;
    }
    if (!SqliteUtils::CopyFile(backupPath, tmpPath)) {
        return false;
    }
    // Checkpoint WAL into the main db file before deleting WAL, so that deleting WAL won't lose data.
    // Checkpoint failure does not block restore: the backup will replace the db anyway.
    auto conn = AcquireConnection(false);
    int32_t errCode = (conn == nullptr) ? E_ERROR : conn->TryCheckPoint(true);
    if (errCode != E_OK) {
        LOG_WARN("checkpoint failed, errCode %{public}d, continue restore, %{public}s", errCode,
            SqliteUtils::Anonymous(newPath).c_str());
    }
    conn = nullptr;
    CloseAllConnections();
    return Connection::Rename(config_, tmpPath, backupPath) == E_OK;
}

int ConnPool::RestoreByCopy(const std::string &newPath, const std::string &backupPath)
{
    CloseAllConnections();
    Connection::Delete(config_);
    if (config_.GetPath() != newPath) {
        RdbStoreConfig config(newPath);
        config.SetPath(newPath);
        Connection::Delete(config);
    }
    bool copyRet = SqliteUtils::CopyFile(backupPath, newPath);
    int errCode = ReopenRestoredDb();
    return copyRet ? errCode : E_ERROR;
}

int ConnPool::ValidateAndPruneDb(const std::string &sourcePath)
{
    if (!CheckIntegrity(sourcePath)) {
        LOG_ERROR("backup file is corrupted, %{public}s", SqliteUtils::Anonymous(sourcePath).c_str());
        return E_SQLITE_CORRUPT;
    }
    if (SqliteUtils::GetFileSize(sourcePath + "-wal") != 0) {
        LOG_ERROR("Wal file exist, %{public}s", SqliteUtils::Anonymous(sourcePath).c_str());
        return E_SQLITE_CORRUPT;
    }
    SqliteUtils::DeleteFile(sourcePath + "-shm");
    SqliteUtils::DeleteFile(sourcePath + "-wal");
    return E_OK;
}

int ConnPool::RestoreMasterDb(const std::string &newPath, const std::string &backupPath)
{
    int errCode = ValidateAndPruneDb(backupPath);
    if (errCode != E_OK) {
        return errCode;
    }

    if (TryRestoreByRename(backupPath, newPath)) {
        return ReopenRestoredDb();
    }
    return RestoreByCopy(newPath, backupPath);
}

int ConnPool::Rekey(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    int errCode = E_OK;
    auto [connection, readers] = AcquireAll(std::chrono::seconds(WAIT_TIME));
    if (connection == nullptr) {
        return E_DATABASE_BUSY;
    }
    CloseAllConnections();
    auto key = config_.GetEncryptKey();
    readers.clear();
 
    errCode = connection->Rekey(cryptoParam);
    if (errCode != E_OK) {
        LOG_ERROR("ReKey failed, err = %{public}d", errCode);
        key.assign(key.size(), 0);
        return errCode;
    }
    config_.ResetEncryptKey(cryptoParam.encryptKey_);
    connection = nullptr;
    auto initRes = Init();
    if (initRes.first != E_OK) {
        LOG_ERROR("Init fail, errCode:%{public}d", initRes.first);
        config_.ResetEncryptKey(key);
        key.assign(key.size(), 0);
        initRes = Init();
        return initRes.first;
    }
    return E_OK;
}

std::stack<BaseTransaction> &ConnPool::GetTransactionStack()
{
    return transactionStack_;
}

std::mutex &ConnPool::GetTransactionStackMutex()
{
    return transactionStackMutex_;
}

std::pair<int32_t, std::shared_ptr<Conn>> ConnPool::DisableWal()
{
    return Init(true, true);
}

int ConnPool::EnableWal()
{
    auto [errCode, node] = Init();
    return errCode;
}

int32_t ConnectionPool::Dump(bool isWriter, const char *header)
{
    Container *container = (isWriter || maxReader_ == 0) ? &writers_ : &readers_;
    container->Dump(header, transCount_ + isInTransaction_);
    if (!trans_.Empty() && isWriter) {
        trans_.Dump(header, transCount_ + isInTransaction_);
    }
    temps_.Dump(header, 0);
    return E_OK;
}

ConnPool::ConnNode::ConnNode(std::shared_ptr<Conn> conn) : connect_(std::move(conn))
{
}

std::shared_ptr<Conn> ConnPool::ConnNode::GetConnect()
{
    tid_ = gettid();
    time_ = steady_clock::now();
    return connect_;
}

int64_t ConnPool::ConnNode::GetUsingTime() const
{
    auto time = steady_clock::now() - time_;
    return duration_cast<milliseconds>(time).count();
}

int32_t ConnPool::ConnNode::Unused(int32_t count, bool timeout)
{
    if (connect_ == nullptr) {
        return E_OK;
    }

    connect_->ClearCache();
    int32_t errCode = E_INNER_WARNING;
    if (count <= 0) {
        errCode = connect_->TryCheckPoint(timeout);
    }

    time_ = steady_clock::now();
    if (!connect_->IsWriter()) {
        tid_ = 0;
    }
    return errCode;
}

bool ConnPool::ConnNode::IsWriter() const
{
    if (connect_ != nullptr) {
        return connect_->IsWriter();
    }
    return false;
}

void ConnPool::Container::InitMembers(Creator creator, int32_t max, int32_t timeout, bool disable)
{
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        disable_ = true;
        WaitForExtension(lock);
        disable_ = disable;
        max_ = max;
        creator_ = creator;
        timeout_ = std::chrono::seconds(timeout);
    }
    cond_.notify_all();
}

int ConnectionPool::Container::Interrupt()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    for (auto it = details_.begin(); it != details_.end();) {
        auto conn = it->lock();
        if (conn == nullptr || conn->connect_ == nullptr) {
            it = details_.erase(it);
            continue;
        }
        conn->connect_->Interrupt();
        ++it;
    }
    return E_OK;
}

std::pair<int32_t, std::shared_ptr<ConnPool::ConnNode>> ConnPool::Container::Initialize(
    Creator creator, int32_t max, int32_t timeout, bool disable, bool acquire)
{
    std::shared_ptr<ConnNode> connNode = nullptr;
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        disable_ = true;
        WaitForExtension(lock);
        disable_ = disable;
        max_ = max;
        creator_ = creator;
        timeout_ = std::chrono::seconds(timeout);
        // Keep initialization atomic under the pool lock.
        for (int i = 0; i < max_; ++i) {
            auto errCode = ExtendNode();
            if (errCode != E_OK) {
                nodes_.clear();
                details_.clear();
                return { errCode, nullptr };
            }
        }

        if (acquire && count_ > 0) {
            connNode = nodes_.back();
            nodes_.pop_back();
            count_--;
        }
    }
    cond_.notify_all();
    return { E_OK, connNode };
}

int32_t ConnPool::Container::ConfigLocale(const std::string &locale)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    for (auto it = details_.begin(); it != details_.end();) {
        auto conn = it->lock();
        if (conn == nullptr || conn->connect_ == nullptr) {
            it = details_.erase(it);
            continue;
        }
        int32_t errCode = conn->connect_->ConfigLocale(locale);
        if (errCode != E_OK) {
            LOG_ERROR("ConfigLocale failed %{public}d", errCode);
            return errCode;
        }
        ++it;
    }
    return E_OK;
}

int32_t ConnPool::Container::SetTokenizer(Tokenizer tokenizer)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    for (auto it = details_.begin(); it != details_.end();) {
        auto conn = it->lock();
        if (conn == nullptr || conn->connect_ == nullptr) {
            it = details_.erase(it);
            continue;
        }
        int32_t errCode = conn->connect_->SetTokenizer(tokenizer);
        if (errCode != E_OK) {
            LOG_ERROR("SetTokenizer failed %{public}d", errCode);
            return errCode;
        }
        ++it;
    }
    return E_OK;
}

std::pair<int, std::shared_ptr<ConnPool::ConnNode>> ConnPool::Container::Acquire(std::chrono::milliseconds milliS)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    auto interval = (milliS == INVALID_TIME)
                        ? timeout_
                        : std::min(milliS, std::chrono::duration_cast<std::chrono::milliseconds>(timeout_));
    if (max_ == 0) {
        return { E_ERROR, nullptr };