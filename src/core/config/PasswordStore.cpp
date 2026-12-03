#include "config/PasswordStore.h"

#include "config/LegacyMigration.h"

#include "ProductInfo.h"

#ifdef FAXPROGRAMM_HAVE_KEYCHAIN
#include <QEventLoop>

#include <qt6keychain/keychain.h>
#endif

namespace faxprogramm {

QString PasswordStore::sipKey(const QString &locationId)
{
    return locationId + QStringLiteral("/sip");
}

QString PasswordStore::phonebookKey(const QString &locationId)
{
    return locationId + QStringLiteral("/phonebook");
}

#ifdef FAXPROGRAMM_HAVE_KEYCHAIN

namespace {

// Starts the job and waits for it.
PasswordStore::Result run(QKeychain::Job &job, QString *error)
{
    bool done = false;
    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, [&done, &loop] {
        done = true;
        loop.quit();
    });
    job.setAutoDelete(false);
    job.start();
    if (!done)
        loop.exec(QEventLoop::ExcludeUserInputEvents);

    if (error)
        *error = job.error() == QKeychain::NoError ? QString() : job.errorString();
    switch (job.error()) {
    case QKeychain::NoError: return PasswordStore::Result::Ok;
    case QKeychain::EntryNotFound: return PasswordStore::Result::NotFound;
    case QKeychain::NoBackendAvailable:
    case QKeychain::NotImplemented: return PasswordStore::Result::Unavailable;
    default: return PasswordStore::Result::Failed;
    }
}

class KeychainPasswordStore : public PasswordStore
{
public:
    Result read(const QString &key, QString *password, QString *error) override
    {
        QString value;
        Result result = readFrom(service(), key, &value, error);
        if (result == Result::NotFound && service() != legacyService()) {
            // Entries saved before the rename from "Faxwerk": move them over.
            QString legacyError;
            if (readFrom(legacyService(), key, &value, &legacyError) == Result::Ok) {
                result = Result::Ok;
                if (error)
                    error->clear();
                if (write(key, value, nullptr) == Result::Ok) {
                    QKeychain::DeletePasswordJob job(legacyService());
                    job.setKey(key);
                    run(job, nullptr);
                }
            }
        }
        if (password)
            *password = result == Result::Ok ? value : QString();
        return result;
    }

    Result write(const QString &key, const QString &password, QString *error) override
    {
        QKeychain::WritePasswordJob job(service());
        job.setKey(key);
        job.setTextData(password);
        return run(job, error);
    }

    Result remove(const QString &key, QString *error) override
    {
        QKeychain::DeletePasswordJob job(service());
        job.setKey(key);
        return run(job, error);
    }

private:
    static QString service() { return QStringLiteral(FAXPROGRAMM_PRODUCT_NAME); }
    static QString legacyService() { return QString::fromLatin1(kLegacyProductName); }

    static Result readFrom(const QString &serviceName, const QString &key, QString *password, QString *error)
    {
        QKeychain::ReadPasswordJob job(serviceName);
        job.setKey(key);
        const Result result = run(job, error);
        *password = result == Result::Ok ? job.textData() : QString();
        return result;
    }
};

} // namespace

std::unique_ptr<PasswordStore> PasswordStore::createSystem()
{
    return std::make_unique<KeychainPasswordStore>();
}

#else

std::unique_ptr<PasswordStore> PasswordStore::createSystem()
{
    return nullptr;
}

#endif

} // namespace faxprogramm
