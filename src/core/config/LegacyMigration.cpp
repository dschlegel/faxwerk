#include "config/LegacyMigration.h"

#include "ProductInfo.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace faxprogramm {

namespace {

QString iniPath(const QString &product, const QString &name)
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, product, name).fileName();
}

void copyFile(const QString &from, const QString &to)
{
    if (!QFileInfo::exists(from) || QFileInfo::exists(to))
        return;
    QDir().mkpath(QFileInfo(to).absolutePath());
    QFile::copy(from, to);
}

void copyTree(const QString &from, const QString &to)
{
    if (!QFileInfo(from).isDir() || QFileInfo::exists(to))
        return;
    const QDir source(from);
    QDirIterator it(from, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    QDir().mkpath(to);
    while (it.hasNext()) {
        const QString file = it.next();
        copyFile(file, QDir(to).filePath(source.relativeFilePath(file)));
    }
}

} // namespace

void migrateLegacyData()
{
    const QString product = QStringLiteral(FAXPROGRAMM_PRODUCT_NAME);
    const QString legacyProduct = QString::fromLatin1(kLegacyProductName);
    if (product == legacyProduct)
        return;

    copyFile(iniPath(legacyProduct, QString::fromLatin1(kLegacyIniName)),
             iniPath(product, QStringLiteral("faxprogramm")));

    // The app data directory ends in the application name (no organization
    // name is set): ~/.local/share/<name>, %APPDATA%\<name>,
    // ~/Library/Application Support/<name>.
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appData.isEmpty() || QFileInfo(appData).fileName() != QCoreApplication::applicationName())
        return;
    copyTree(QFileInfo(appData).dir().filePath(legacyProduct), appData);
}

} // namespace faxprogramm
