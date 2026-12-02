/**
 * <summary>Tests for the two updater rules added after review: the zip's long listing and where a download may be redirected.</summary>
 * <remarks>
 * The listings are in the exact form "unzip -Z" printed for the sister
 * project Wobbledock's 3.3.1 release zip on 1st December 2026, with the
 * program's name changed and lines changed or added per case.
 * The rest of UpdateRules is covered by tst_spec_updaterules.
 * </remarks>
 */
#include <QtTest>

#include "UpdateRules.h"

using namespace Draggables::UpdateRules;

/** <summary>Tests for zipListingSafe and redirectAllowed.</summary> */
class TstUpdateRules : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>A listing shaped like the real release zip's.</summary>
     * <param name="extra">Entry lines to add before the totals.</param>
     * <param name="total">The uncompressed total the closing line gives.</param>
     * <returns>The listing.</returns>
     */
    static QString listing(const QString &extra = QString(), qint64 total = 2412760)
    {
        return QStringLiteral("Archive:  draggables-v3.3.1.zip\n"
                              "Zip file size: 786787 bytes, number of entries: 12\n"
                              "-rwxr-xr-x  3.0 unx     2072 tx defN 26-Dec-01 19:34 install.sh\n"
                              "drwxrwxr-x  3.0 unx        0 bx stor 26-Dec-01 19:34 bin/\n"
                              "-rwxr-xr-x  3.0 unx  2372352 bx defN 26-Dec-01 19:34 bin/draggables\n")
            + extra + QStringLiteral("12 files, %1 bytes uncompressed, 784751 bytes compressed:  67.5%\n").arg(total);
    }

private Q_SLOTS:
    /** <summary>The real zip's shape passes.</summary> */
    void realListingPasses() { QVERIFY(zipListingSafe(listing(), 500LL * 1024 * 1024)); }

    /** <summary>A link anywhere in the zip fails, since later entries could be written through it.</summary> */
    void linkFails()
    {
        QVERIFY(!zipListingSafe(listing(QStringLiteral("lrwxrwxrwx  3.0 unx        4 bx stor 26-Dec-01 20:41 share\n")), 500LL * 1024 * 1024));
    }

    /** <summary>Any entry type other than a plain file or folder fails.</summary> */
    void oddTypeFails()
    {
        QVERIFY(!zipListingSafe(listing(QStringLiteral("prw-r--r--  3.0 unx        0 bx stor 26-Dec-01 20:41 fifo\n")), 500LL * 1024 * 1024));
    }

    /** <summary>Too much once unpacked fails; exactly the limit passes.</summary> */
    void sizeLimit()
    {
        QVERIFY(!zipListingSafe(listing(QString(), 1001), 1000));
        QVERIFY(zipListingSafe(listing(QString(), 1000), 1000));
    }

    /** <summary>A listing with no closing totals line fails, so a cut short listing is never trusted.</summary> */
    void missingTotalsFails()
    {
        QString l = listing();
        l.truncate(l.indexOf(QStringLiteral("12 files")));
        QVERIFY(!zipListingSafe(l, 500LL * 1024 * 1024));
        QVERIFY(!zipListingSafe(QString(), 500LL * 1024 * 1024));
    }

    /** <summary>Windows line endings are read the same.</summary> */
    void crlf() { QVERIFY(zipListingSafe(listing().replace(QStringLiteral("\n"), QStringLiteral("\r\n")), 500LL * 1024 * 1024)); }

    /** <summary>GitHub's own download hosts over HTTPS are followed.</summary> */
    void githubHostsAllowed()
    {
        const QString trust = QString::fromLatin1(kTrustedPrefix);
        QVERIFY(redirectAllowed(QUrl(QStringLiteral("https://objects.githubusercontent.com/github-production-release-asset/1/2?x=y")), trust));
        QVERIFY(redirectAllowed(QUrl(QStringLiteral("https://release-assets.githubusercontent.com/a/b")), trust));
        QVERIFY(redirectAllowed(QUrl(QStringLiteral("https://github.com/c0def0rc0ffee/Draggables/releases/download/v3.4.0/x.zip")), trust));
        QVERIFY(redirectAllowed(QUrl(QStringLiteral("https://api.github.com/repositories/1/releases/latest")), trust));
    }

    /** <summary>Anywhere else, plain HTTP to GitHub, or an address with a user name is refused.</summary> */
    void othersRefused()
    {
        const QString trust = QString::fromLatin1(kTrustedPrefix);
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("https://example.com/x.zip")), trust));
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("https://objects.githubusercontent.com.example.com/x")), trust));
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("http://objects.githubusercontent.com/x")), trust));
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("https://user:pass@github.com/x")), trust));
        QVERIFY(!redirectAllowed(QUrl(), trust));
    }

    /** <summary>A test server may redirect within itself, on the same scheme, host and port only.</summary> */
    void testServer()
    {
        const QString trust = QStringLiteral("http://127.0.0.1:18931/repo");
        QVERIFY(redirectAllowed(QUrl(QStringLiteral("http://127.0.0.1:18931/elsewhere/x.zip")), trust));
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("http://127.0.0.1:18932/x.zip")), trust));
        QVERIFY(!redirectAllowed(QUrl(QStringLiteral("https://127.0.0.1:18931/x.zip")), trust));
    }
};

QTEST_GUILESS_MAIN(TstUpdateRules)
#include "tst_updaterules.moc"
