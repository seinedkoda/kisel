#include "executable_file.hpp"

#include <QBuffer>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileDialog>
#include <QImageReader>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryFile>

using namespace Qt::StringLiterals;
using namespace kisel;

ExecutableFile::ExecutableFile(const QString& path, bool loadIcon)
{
    setPath(path, loadIcon);
}

void ExecutableFile::setPath(const QString& newPath, bool updateIcon)
{
    m_fileInfo.setFile(newPath);
    updateId();
    if (updateIcon) {
        if (!loadIcon()) {
            m_icon = QIcon();
        }
    }
}

void ExecutableFile::updateId()
{
    if (!m_fileInfo.exists()) {
        m_id.clear();
        return;
    }

    const QString name = cleanName();

    // Generate an 8-character MD5 hash of the canonical path to the .exe (for uniqueness)
    QByteArray hashBytes = QCryptographicHash::hash(m_fileInfo.canonicalFilePath().toUtf8(), QCryptographicHash::Md5).toHex();
    QString pathHash = QString::fromUtf8(hashBytes.left(8));

    m_id = QStringLiteral("%1-%2").arg(name, pathHash);
}

QString ExecutableFile::cleanName() const
{
    QString cleanName = m_fileInfo.baseName().toLower();

    // Replace any special characters and spaces with a hyphen
    static const QRegularExpression nonAlphaNum(
        "[^\\p{L}\\p{N}-]+"_L1,
        QRegularExpression::UseUnicodePropertiesOption);
    cleanName.replace(nonAlphaNum, "-"_L1);

    // Removing duplicate and hanging hyphens
    static const QRegularExpression multiHyphen("-+"_L1);
    cleanName.replace(multiHyphen, "-"_L1);
    cleanName = cleanName.trimmed();
    static QRegularExpression hangHyphen("^-+|-+$"_L1);
    cleanName.remove(hangHyphen);

    return cleanName;
}

QString ExecutableFile::id() const
{
    return m_id;
}

QString ExecutableFile::path() const
{
    return m_fileInfo.filePath();
}

QDir ExecutableFile::dir() const
{
    return m_fileInfo.dir();
}

QString ExecutableFile::dirPath() const
{
    return m_fileInfo.path();
}

QString ExecutableFile::name() const
{
    return m_fileInfo.fileName();
}

QString ExecutableFile::baseName() const
{
    return m_fileInfo.baseName();
}

bool ExecutableFile::isValid() const
{
    if (!m_fileInfo.isFile()) {
        return false;
    }

    const QString& suffix = m_fileInfo.suffix().toLower();
    return suffix == "exe"_L1 || suffix == "msi"_L1 || suffix == "bat"_L1 || suffix == "cmd"_L1;
}

bool ExecutableFile::isMsi() const
{
    return m_fileInfo.suffix().toLower() == "msi"_L1;
}

bool ExecutableFile::isCmd() const
{
    const QString& suffix = m_fileInfo.suffix().toLower();
    return suffix == "bat"_L1 || suffix == "cmd"_L1;
}

const QIcon& ExecutableFile::icon() const
{
    return m_icon;
}

bool ExecutableFile::loadIcon()
{
    if (!isValid()) {
        m_icon = QIcon();
        return false;
    }

    QString bestIconGroupName = findBestIconGroupName();

    QTemporaryFile tempIconGroupFile(QDir::tempPath() % "/"_L1 % name() % "_icon_group_XXXXXX.ico"_L1);
    if (!tempIconGroupFile.open()) {
        qCritical() << "Failed to open temporary icon group file";
        return false;
    }

    if (!extractIconGroup(bestIconGroupName, tempIconGroupFile.fileName())) {
        return false;
    }

    // Load all images from the temporary file before it is removed.
    QIcon icon;
    QImageReader reader(tempIconGroupFile.fileName());
    const int imageCount = reader.imageCount();
    for (int i = 0; i < qMax(1, imageCount); ++i) {
        if (imageCount > 1) {
            reader.jumpToImage(i);
        }
        const QImage image = reader.read();
        if (!image.isNull()) {
            icon.addPixmap(QPixmap::fromImage(image));
        }
    }
    if (icon.isNull()) {
        const QPixmap pixmap(tempIconGroupFile.fileName());
        if (!pixmap.isNull()) {
            icon = QIcon(pixmap);
        }
    }
    if (icon.isNull()) {
        qCritical() << "Failed to load extracted icon from the temporary file";
        return false;
    }

    m_icon = std::move(icon);
    return true;
}

QString ExecutableFile::findBestIconGroupName() const
{
    QProcess process;
    process.start("wrestool"_L1, { "-l"_L1, "-t14"_L1, path() }); // t14 - icon group

    if (!process.waitForFinished() || process.exitCode() != 0) {
        qCritical() << "Error while searching for best icon name using wrestool:" << process.readAllStandardError();
        return { };
    }

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    static const QRegularExpression regex(R"(--name='?(?<name>[^'\s]+)'?.*size=(?<size>\d+))"_L1);

    QString bestIconName = "";
    int maxIconSize = -1;
    for (const QString& line : lines) {
        QRegularExpressionMatch match = regex.match(line);
        if (match.hasMatch()) {
            int size = match.captured("size"_L1).toInt();
            if (size > maxIconSize) {
                bestIconName = match.captured("name"_L1);
                maxIconSize = size;
            }
        }
    }

    return bestIconName;
}

bool ExecutableFile::extractIconGroup(const QString& groupName, const QString& outputPath) const
{
    QProcess process;
    process.start("wrestool"_L1, { "-x"_L1, QStringLiteral("--name=%1").arg(groupName), path(), "-o"_L1, outputPath });

    if (!process.waitForFinished() || process.exitCode() != 0) {
        qCritical() << "Error while extracting icon group from exe using wrestool:" << process.readAllStandardError();
        return false;
    }

    return true;
}

QString ExecutableFile::saveIcon(const QDir& outputDir, QSize size) const
{
    const QPixmap& pixmap = m_icon.pixmap(size);
    if (pixmap.isNull()) {
        qCritical() << "Cannot save an empty icon";
        return { };
    }

    QByteArray bytes;
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::WriteOnly)) {
        qCritical() << "Failed to open a buffer for writing the icon";
        return { };
    }

    if (!pixmap.save(&buffer, "PNG")) {
        qCritical() << "Failed to save the icon to the buffer";
        return { };
    }

    buffer.close();

    const QByteArray hashBytes = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex().left(12);
    QString hashString = QString::fromLatin1(hashBytes);

    if (!outputDir.exists() && !outputDir.mkpath("."_L1)) {
        qCritical() << "Failed to create output icon directory:" << outputDir.path();
        return { };
    }

    const QString fileName = QStringLiteral("%1_%2.png").arg(name(), hashString);
    QString savePath = outputDir.filePath(fileName);
    if (!pixmap.save(savePath, "PNG")) {
        qCritical() << "Failed to save the icon:" << savePath;
        return { };
    }

    return savePath;
}

QFileInfo ExecutableFile::getExecutableFileInfo(QWidget* parent, const QString& dirPath)
{
    return QFileInfo(QFileDialog::getOpenFileName(
        parent,
        QCoreApplication::translate("executablefile", "Select the executable file"),
        dirPath,
        QCoreApplication::translate("executablefile", "Executable files (*.exe *.msi *.bat *.cmd);;All files (*.*)")));
}

QString ExecutableFile::getSteamAppIdFromFile() const
{
    QFile steamAppIdFile(m_fileInfo.dir().filePath("steam_appid.txt"_L1));
    if (steamAppIdFile.open(QIODevice::ReadOnly)) {
        return steamAppIdFile.readLine().trimmed();
    }
    return { };
}