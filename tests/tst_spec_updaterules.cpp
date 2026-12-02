/**
 * <summary>Spec only tests for UpdateRules.</summary>
 * <remarks>
 * Written from the comments in UpdateRules.h alone, without reading any
 * implementation, for the sister project Wobbledock, whose rules these are
 * function for function (PLAN.md section 17.6); carried over with the names
 * and addresses changed. The version numbers in the cases are that
 * project's and are only examples. Where the wording leaves a case open,
 * the test leaves it out rather than guess. Addresses use the reserved
 * example.test domain. The two settings keys are covered by tst_updatekeys.
 * </remarks>
 */
#include <QtTest>

#include "UpdateRules.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Draggables::UpdateRules;

/** <summary>Spec tests for UpdateRules.</summary> */
class TstSpecUpdateRules : public QObject
{
    Q_OBJECT

private:
    /** <summary>The trusted address used by the release tests.</summary> <returns>A prefix on the example domain.</returns> */
    static QString prefix() { return QStringLiteral("https://example.test/proj"); }

    /**
     * <summary>Makes a Version from three numbers.</summary>
     * <param name="a">Major.</param>
     * <param name="b">Minor.</param>
     * <param name="c">Build.</param>
     * <returns>The version.</returns>
     */
    static Version ver(int a, int b, int c)
    {
        Version v;
        v.major = a;
        v.minor = b;
        v.build = c;
        return v;
    }

    /**
     * <summary>Makes one asset object.</summary>
     * <param name="name">The file name.</param>
     * <param name="url">The download address.</param>
     * <returns>The JSON object.</returns>
     */
    static QJsonObject asset(const QString &name, const QString &url)
    {
        QJsonObject o;
        o.insert(QStringLiteral("name"), name);
        o.insert(QStringLiteral("browser_download_url"), url);
        return o;
    }

    /**
     * <summary>Makes a release object that is valid unless changed.</summary>
     * <param name="assets">The assets to carry.</param>
     * <returns>The JSON object.</returns>
     */
    static QJsonObject goodRelease(const QJsonArray &assets = QJsonArray())
    {
        QJsonObject o;
        o.insert(QStringLiteral("tag_name"), QStringLiteral("v3.4.0"));
        o.insert(QStringLiteral("html_url"), prefix() + QStringLiteral("/releases/tag/v3.4.0"));
        o.insert(QStringLiteral("draft"), false);
        o.insert(QStringLiteral("prerelease"), false);
        o.insert(QStringLiteral("assets"), assets);
        return o;
    }

    /**
     * <summary>Turns an object into the bytes GitHub would send.</summary>
     * <param name="o">The object.</param>
     * <returns>Compact JSON.</returns>
     */
    static QByteArray bytes(const QJsonObject &o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }

    /**
     * <summary>A 64 character hex string made of one digit.</summary>
     * <param name="c">The hex digit.</param>
     * <returns>Sixty four of it.</returns>
     */
    static QByteArray sum(char c) { return QByteArray(64, c); }

private Q_SLOTS:
    /** <summary>A plain three part version reads as its parts.</summary> */
    void parseVersionPlain()
    {
        const Version v = parseVersion(QStringLiteral("3.4.0"));
        QVERIFY(v.isValid());
        QCOMPARE(v.major, 3);
        QCOMPARE(v.minor, 4);
        QCOMPARE(v.build, 0);
        QCOMPARE(v.toString(), QStringLiteral("3.4.0"));
    }

    /** <summary>One leading v or V and spaces round the text are ignored.</summary> */
    void parseVersionPrefixAndSpaces()
    {
        for (const char *t : {"v3.4.0", "V3.4.0", "  3.4.0  ", " v3.4.0 ", "\t3.4.0\n"}) {
            const Version v = parseVersion(QString::fromLatin1(t));
            QVERIFY2(v.isValid(), t);
            QCOMPARE(v.toString(), QStringLiteral("3.4.0"));
        }
    }

    /** <summary>Two leading v letters make it invalid.</summary> */
    void parseVersionTwoVs()
    {
        QVERIFY(!parseVersion(QStringLiteral("vv3.4.0")).isValid());
    }

    /** <summary>dev, empty and spaces only are invalid.</summary> */
    void parseVersionDevAndEmpty()
    {
        QVERIFY(!parseVersion(QStringLiteral("dev")).isValid());
        QVERIFY(!parseVersion(QString()).isValid());
        QVERIFY(!parseVersion(QStringLiteral("   ")).isValid());
        QVERIFY(!parseVersion(QStringLiteral("v")).isValid());
    }

    /** <summary>An invalid version has parts of minus one and an empty text.</summary> */
    void invalidVersionShape()
    {
        const Version v = parseVersion(QStringLiteral("dev"));
        QCOMPARE(v.major, -1);
        QCOMPARE(v.minor, -1);
        QCOMPARE(v.build, -1);
        QVERIFY(v.toString().isEmpty());
        QVERIFY(!Version().isValid());
    }

    /** <summary>Fewer or more than three parts are invalid.</summary> */
    void parseVersionWrongPartCount()
    {
        for (const char *t : {"3", "3.4", "v3.4.0.1", "3.4.0.1.2"})
            QVERIFY2(!parseVersion(QString::fromLatin1(t)).isValid(), t);
    }

    /** <summary>An empty part is invalid.</summary> */
    void parseVersionEmptyParts()
    {
        for (const char *t : {"3..0", ".4.0", "3.4.", "..", "..."})
            QVERIFY2(!parseVersion(QString::fromLatin1(t)).isValid(), t);
    }

    /** <summary>A sign, a letter or a suffix is invalid.</summary> */
    void parseVersionSignsLettersSuffixes()
    {
        for (const char *t : {"+3.4.0", "-3.4.0", "3.-4.0", "3.4.-1", "3.4.+0", "3.4.0-rc1", "3.4.0rc1", "3.4.0+build",
                              "a.b.c", "3.x.0", "3.4.0a", "0x3.4.0"})
            QVERIFY2(!parseVersion(QString::fromLatin1(t)).isValid(), t);
    }

    /** <summary>A part of 99999 is allowed and 100000 is not, in each position.</summary> */
    void parseVersionLimit()
    {
        const Version top = parseVersion(QStringLiteral("99999.99999.99999"));
        QVERIFY(top.isValid());
        QCOMPARE(top.major, 99999);
        QCOMPARE(top.minor, 99999);
        QCOMPARE(top.build, 99999);
        QVERIFY(!parseVersion(QStringLiteral("100000.0.0")).isValid());
        QVERIFY(!parseVersion(QStringLiteral("0.100000.0")).isValid());
        QVERIFY(!parseVersion(QStringLiteral("0.0.100000")).isValid());
        QVERIFY(parseVersion(QStringLiteral("0.0.0")).isValid());
    }

    /** <summary>Leading noughts are read as the number.</summary> */
    void parseVersionLeadingNoughts()
    {
        const Version v = parseVersion(QStringLiteral("03.04.00"));
        QVERIFY(v.isValid());
        QCOMPARE(v.major, 3);
        QCOMPARE(v.minor, 4);
        QCOMPARE(v.build, 0);
        QCOMPARE(v.toString(), QStringLiteral("3.4.0"));
    }

    /** <summary>Compare orders by major, then minor, then build, numerically.</summary> */
    void compareOrdering()
    {
        QVERIFY(compare(ver(3, 4, 0), ver(3, 4, 0)) == 0);
        QVERIFY(compare(ver(4, 0, 0), ver(3, 9, 9)) > 0);
        QVERIFY(compare(ver(3, 9, 9), ver(4, 0, 0)) < 0);
        QVERIFY(compare(ver(3, 10, 0), ver(3, 9, 0)) > 0);
        QVERIFY(compare(ver(3, 4, 1), ver(3, 4, 0)) > 0);
        QVERIFY(compare(ver(3, 4, 0), ver(3, 4, 1)) < 0);
        QVERIFY(compare(ver(2, 99, 99), ver(3, 0, 0)) < 0);
    }

    /** <summary>A newer release is offered, whether given as a version or a tag.</summary> */
    void shouldOfferNewer()
    {
        QVERIFY(shouldOffer(QStringLiteral("3.3.1"), QStringLiteral("3.4.0"), QString()));
        QVERIFY(shouldOffer(QStringLiteral("3.3.1"), QStringLiteral("v3.4.0"), QString()));
        QVERIFY(shouldOffer(QStringLiteral("3.9.0"), QStringLiteral("3.10.0"), QString()));
    }

    /** <summary>The same or an older release is not offered.</summary> */
    void shouldOfferNotSameOrOlder()
    {
        QVERIFY(!shouldOffer(QStringLiteral("3.4.0"), QStringLiteral("3.4.0"), QString()));
        QVERIFY(!shouldOffer(QStringLiteral("3.4.0"), QStringLiteral("v3.4.0"), QString()));
        QVERIFY(!shouldOffer(QStringLiteral("3.4.0"), QStringLiteral("3.3.9"), QString()));
    }

    /** <summary>The skipped version is not offered.</summary> */
    void shouldOfferSkipped()
    {
        QVERIFY(!shouldOffer(QStringLiteral("3.3.1"), QStringLiteral("3.4.0"), QStringLiteral("3.4.0")));
    }

    /** <summary>A release newer than the skipped one is offered.</summary> */
    void shouldOfferNewerThanSkipped()
    {
        QVERIFY(shouldOffer(QStringLiteral("3.3.1"), QStringLiteral("3.5.0"), QStringLiteral("3.4.0")));
    }

    /** <summary>A development build is never offered anything.</summary> */
    void shouldOfferDevNever()
    {
        QVERIFY(!shouldOffer(QStringLiteral("dev"), QStringLiteral("99.0.0"), QString()));
        QVERIFY(!shouldOffer(QStringLiteral("dev"), QStringLiteral("3.4.0"), QStringLiteral("3.3.0")));
    }

    /** <summary>A latest that is not a version is never offered, nor is an empty current.</summary> */
    void shouldOfferUnreadable()
    {
        QVERIFY(!shouldOffer(QStringLiteral("3.3.1"), QStringLiteral("latest"), QString()));
        QVERIFY(!shouldOffer(QStringLiteral("3.3.1"), QString(), QString()));
        QVERIFY(!shouldOffer(QString(), QStringLiteral("3.4.0"), QString()));
    }

    /** <summary>The .deb path is a package install whatever the data folder.</summary> */
    void installKindPackage()
    {
        QCOMPARE(installKind(QStringLiteral("/usr/bin/draggables"), QStringLiteral("/data/share")), InstallKind::Package);
        QCOMPARE(installKind(QStringLiteral("/usr/bin/draggables"), QString()), InstallKind::Package);
    }

    /** <summary>Near misses of the package path are Other.</summary> */
    void installKindPackageNearMisses()
    {
        QCOMPARE(installKind(QStringLiteral("/usr/local/bin/draggables"), QStringLiteral("/data/share")), InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("/usr/bin/draggables-dev"), QStringLiteral("/data/share")), InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("/opt/usr/bin/draggables"), QStringLiteral("/data/share")), InstallKind::Other);
        QCOMPARE(installKind(QString(), QStringLiteral("/data/share")), InstallKind::Other);
    }

    /** <summary>The exact data folder path is a user zip install.</summary> */
    void installKindUserZip()
    {
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables/bin/draggables"), QStringLiteral("/data/share")),
                 InstallKind::UserZip);
    }

    /** <summary>Doubled or trailing slashes are tidied on both paths before comparing.</summary> */
    void installKindTidiesSlashes()
    {
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables/bin/draggables"), QStringLiteral("/data/share/")),
                 InstallKind::UserZip);
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables/bin/draggables"), QStringLiteral("/data//share")),
                 InstallKind::UserZip);
        QCOMPARE(installKind(QStringLiteral("/data//share//draggables//bin/draggables"), QStringLiteral("/data/share")),
                 InstallKind::UserZip);
    }

    /** <summary>An empty or relative data folder never gives a user zip install.</summary> */
    void installKindEmptyOrRelativeDataHome()
    {
        QCOMPARE(installKind(QStringLiteral("/draggables/bin/draggables"), QString()), InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("share/draggables/bin/draggables"), QStringLiteral("share")), InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("draggables/bin/draggables"), QStringLiteral(".")), InstallKind::Other);
    }

    /** <summary>The development copy under draggables-dev is Other.</summary> */
    void installKindDevCopy()
    {
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables-dev/bin/draggables"), QStringLiteral("/data/share")),
                 InstallKind::Other);
    }

    /** <summary>Any other path, or a different data folder, is Other.</summary> */
    void installKindOther()
    {
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables/bin/draggables"), QStringLiteral("/elsewhere")),
                 InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("/data/share/draggables/bin/other"), QStringLiteral("/data/share")),
                 InstallKind::Other);
        QCOMPARE(installKind(QStringLiteral("/tmp/unpacked/bin/draggables"), QStringLiteral("/data/share")), InstallKind::Other);
    }

    /** <summary>The Debian names for the two supported processors, and nothing for others.</summary> */
    void debArchNames()
    {
        QCOMPARE(debArch(QStringLiteral("x86_64")), QStringLiteral("amd64"));
        QCOMPARE(debArch(QStringLiteral("arm64")), QStringLiteral("arm64"));
        QVERIFY(debArch(QStringLiteral("i386")).isEmpty());
        QVERIFY(debArch(QStringLiteral("riscv64")).isEmpty());
        QVERIFY(debArch(QString()).isEmpty());
    }

    /** <summary>The zip name carries a v and the version.</summary> */
    void zipNameFormat()
    {
        QCOMPARE(zipName(ver(3, 4, 0)), QStringLiteral("draggables-v3.4.0.zip"));
        QCOMPARE(zipName(ver(10, 0, 12)), QStringLiteral("draggables-v10.0.12.zip"));
    }

    /** <summary>The .deb name carries the version and the architecture, and is empty without one.</summary> */
    void debNameFormat()
    {
        QCOMPARE(debName(ver(3, 4, 0), QStringLiteral("amd64")), QStringLiteral("draggables_3.4.0_amd64.deb"));
        QCOMPARE(debName(ver(3, 4, 0), QStringLiteral("arm64")), QStringLiteral("draggables_3.4.0_arm64.deb"));
        QVERIFY(debName(ver(3, 4, 0), QString()).isEmpty());
    }

    /** <summary>An address with the prefix, a slash and more is under it.</summary> */
    void isUnderPlain()
    {
        QVERIFY(isUnder(QUrl(prefix() + QStringLiteral("/releases/x")), prefix()));
        QVERIFY(isUnder(QUrl(prefix() + QStringLiteral("/a")), prefix()));
    }

    /** <summary>The prefix alone is not under itself.</summary> */
    void isUnderPrefixAlone()
    {
        QVERIFY(!isUnder(QUrl(prefix()), prefix()));
    }

    /** <summary>The prefix running straight on into letters is not under it.</summary> */
    void isUnderPrefixRunsOn()
    {
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("-evil/releases/x")), prefix()));
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("x/releases/x")), prefix()));
    }

    /** <summary>A different host or scheme is not under it.</summary> */
    void isUnderOtherHostOrScheme()
    {
        QVERIFY(!isUnder(QUrl(QStringLiteral("https://other.test/proj/releases/x")), prefix()));
        QVERIFY(!isUnder(QUrl(QStringLiteral("http://example.test/proj/releases/x")), prefix()));
    }

    /** <summary>A user name or a password makes it not under.</summary> */
    void isUnderUserInfo()
    {
        QVERIFY(!isUnder(QUrl(QStringLiteral("https://user@example.test/proj/releases/x")), prefix()));
        QVERIFY(!isUnder(QUrl(QStringLiteral("https://user:pw@example.test/proj/releases/x")), prefix()));
    }

    /** <summary>A query or a fragment makes it not under.</summary> */
    void isUnderQueryAndFragment()
    {
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("/releases/x?a=1")), prefix()));
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("/releases/x#frag")), prefix()));
    }

    /** <summary>A dot dot path part makes it not under, wherever it sits.</summary> */
    void isUnderDotDot()
    {
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("/../other/x")), prefix()));
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("/releases/../x")), prefix()));
        QVERIFY(!isUnder(QUrl(prefix() + QStringLiteral("/releases/x/..")), prefix()));
    }

    /** <summary>A good answer gives the version, the page and the files by name.</summary> */
    void parseReleaseGood()
    {
        const QString dl = prefix() + QStringLiteral("/releases/download/v3.4.0/");
        const QJsonArray assets{asset(QStringLiteral("draggables-v3.4.0.zip"), dl + QStringLiteral("draggables-v3.4.0.zip")),
                                asset(QStringLiteral("SHA256SUMS"), dl + QStringLiteral("SHA256SUMS"))};
        const Release r = parseRelease(bytes(goodRelease(assets)), prefix());
        QVERIFY(r.isValid());
        QCOMPARE(r.version.toString(), QStringLiteral("3.4.0"));
        QCOMPARE(r.page, QUrl(prefix() + QStringLiteral("/releases/tag/v3.4.0")));
        QCOMPARE(r.files.size(), 2);
        QCOMPARE(r.files.value(QStringLiteral("SHA256SUMS")), QUrl(dl + QStringLiteral("SHA256SUMS")));
        QCOMPARE(r.files.value(QStringLiteral("draggables-v3.4.0.zip")), QUrl(dl + QStringLiteral("draggables-v3.4.0.zip")));
    }

    /** <summary>A tag without a v, and extra fields, are fine.</summary> */
    void parseReleaseTagWithoutVAndExtras()
    {
        QJsonObject o = goodRelease();
        o.insert(QStringLiteral("tag_name"), QStringLiteral("3.4.0"));
        o.insert(QStringLiteral("body"), QStringLiteral("notes"));
        o.insert(QStringLiteral("id"), 12);
        const Release r = parseRelease(bytes(o), prefix());
        QVERIFY(r.isValid());
        QCOMPARE(r.version.toString(), QStringLiteral("3.4.0"));
    }

    /** <summary>A draft is not usable.</summary> */
    void parseReleaseDraft()
    {
        QJsonObject o = goodRelease();
        o.insert(QStringLiteral("draft"), true);
        QVERIFY(!parseRelease(bytes(o), prefix()).isValid());
    }

    /** <summary>A pre-release is not usable.</summary> */
    void parseReleasePrerelease()
    {
        QJsonObject o = goodRelease();
        o.insert(QStringLiteral("prerelease"), true);
        QVERIFY(!parseRelease(bytes(o), prefix()).isValid());
    }

    /** <summary>A tag that is not a version is not usable.</summary> */
    void parseReleaseBadTag()
    {
        for (const char *t : {"latest", "v3.4", "v3.4.0-rc1", "", "dev"}) {
            QJsonObject o = goodRelease();
            o.insert(QStringLiteral("tag_name"), QString::fromLatin1(t));
            QVERIFY2(!parseRelease(bytes(o), prefix()).isValid(), t);
        }
    }

    /** <summary>A page outside prefix + /releases is not usable.</summary> */
    void parseReleasePageOutside()
    {
        for (const QString &u : {prefix() + QStringLiteral("/issues/1"), prefix() + QStringLiteral("/releases"),
                                 QStringLiteral("https://example.test/proj-evil/releases/tag/v3.4.0"),
                                 QStringLiteral("https://other.test/proj/releases/tag/v3.4.0"), QString()}) {
            QJsonObject o = goodRelease();
            o.insert(QStringLiteral("html_url"), u);
            QVERIFY2(!parseRelease(bytes(o), prefix()).isValid(), qPrintable(u));
        }
    }

    /** <summary>A missing page is not usable.</summary> */
    void parseReleaseNoPage()
    {
        QJsonObject o = goodRelease();
        o.remove(QStringLiteral("html_url"));
        QVERIFY(!parseRelease(bytes(o), prefix()).isValid());
    }

    /** <summary>Assets outside prefix + /releases/download are dropped and the rest kept.</summary> */
    void parseReleaseAssetsOutsideDropped()
    {
        const QString dl = prefix() + QStringLiteral("/releases/download/v3.4.0/");
        const QJsonArray assets{asset(QStringLiteral("good.zip"), dl + QStringLiteral("good.zip")),
                                asset(QStringLiteral("other.zip"), prefix() + QStringLiteral("/other/other.zip")),
                                asset(QStringLiteral("page.zip"), prefix() + QStringLiteral("/releases/page.zip")),
                                asset(QStringLiteral("evil.zip"), QStringLiteral("https://example.test/proj-evil/releases/download/x/evil.zip")),
                                asset(QStringLiteral("away.zip"), QStringLiteral("https://other.test/proj/releases/download/x/away.zip"))};
        const Release r = parseRelease(bytes(goodRelease(assets)), prefix());
        QVERIFY(r.isValid());
        QCOMPARE(r.files.size(), 1);
        QVERIFY(r.files.contains(QStringLiteral("good.zip")));
    }

    /** <summary>An asset name with a slash, a backslash or a leading dot is dropped.</summary> */
    void parseReleaseBadAssetNamesDropped()
    {
        const QString dl = prefix() + QStringLiteral("/releases/download/v3.4.0/");
        const QJsonArray assets{asset(QStringLiteral("good.zip"), dl + QStringLiteral("good.zip")),
                                asset(QStringLiteral("a/b.zip"), dl + QStringLiteral("b.zip")),
                                asset(QStringLiteral("../b.zip"), dl + QStringLiteral("b2.zip")),
                                asset(QStringLiteral("a\\b.zip"), dl + QStringLiteral("b3.zip")),
                                asset(QStringLiteral(".hidden"), dl + QStringLiteral("hidden")),
                                asset(QStringLiteral(".."), dl + QStringLiteral("dd"))};
        const Release r = parseRelease(bytes(goodRelease(assets)), prefix());
        QVERIFY(r.isValid());
        QCOMPARE(r.files.size(), 1);
        QVERIFY(r.files.contains(QStringLiteral("good.zip")));
    }

    /** <summary>A release with no assets is still usable, with no files.</summary> */
    void parseReleaseNoAssets()
    {
        const Release r = parseRelease(bytes(goodRelease()), prefix());
        QVERIFY(r.isValid());
        QVERIFY(r.files.isEmpty());
    }

    /** <summary>A body that is not a JSON object gives an invalid release.</summary> */
    void parseReleaseNotAnObject()
    {
        for (const char *t : {"", "not json", "[]", "[{}]", "\"text\"", "42", "null", "true", "{"})
            QVERIFY2(!parseRelease(QByteArray(t), prefix()).isValid(), t);
    }

    /** <summary>A default release is not valid.</summary> */
    void releaseDefaultInvalid()
    {
        QVERIFY(!Release().isValid());
    }

    /** <summary>Both separators read, and the name is kept.</summary> */
    void parseSumsBothSeparators()
    {
        const QByteArray text = sum('a') + "  one.zip\n" + sum('b') + " *two.zip\n";
        const QMap<QString, QByteArray> m = parseSums(text);
        QCOMPARE(m.size(), 2);
        QCOMPARE(m.value(QStringLiteral("one.zip")), sum('a'));
        QCOMPARE(m.value(QStringLiteral("two.zip")), sum('b'));
    }

    /** <summary>Windows line endings read the same.</summary> */
    void parseSumsCrlf()
    {
        const QByteArray text = sum('a') + "  one.zip\r\n" + sum('b') + " *two.zip\r\n";
        const QMap<QString, QByteArray> m = parseSums(text);
        QCOMPARE(m.size(), 2);
        QCOMPARE(m.value(QStringLiteral("one.zip")), sum('a'));
        QCOMPARE(m.value(QStringLiteral("two.zip")), sum('b'));
    }

    /** <summary>Upper case hex is lowered.</summary> */
    void parseSumsLowersHex()
    {
        const QMap<QString, QByteArray> m = parseSums(sum('A') + "  one.zip\n" + QByteArray(32, 'a') + QByteArray(32, 'F') + "  two.zip\n");
        QCOMPARE(m.value(QStringLiteral("one.zip")), sum('a'));
        QCOMPARE(m.value(QStringLiteral("two.zip")), QByteArray(32, 'a') + QByteArray(32, 'f'));
    }

    /** <summary>Bad lines are skipped and good ones around them kept.</summary> */
    void parseSumsSkipsBadLines()
    {
        QByteArray text;
        text += "\n";
        text += sum('1') + "  good1.zip\n";
        text += QByteArray(63, 'a') + "  short.zip\n";
        text += QByteArray(65, 'a') + "  long.zip\n";
        text += QByteArray(63, 'a') + "g  nothex.zip\n";
        text += sum('a') + " onespace.zip\n";
        text += sum('a') + "\n";
        text += "junk line\n";
        text += "\r\n";
        text += sum('2') + " *good2.zip\n";
        const QMap<QString, QByteArray> m = parseSums(text);
        QCOMPARE(m.size(), 2);
        QVERIFY(m.contains(QStringLiteral("good1.zip")));
        QVERIFY(m.contains(QStringLiteral("good2.zip")));
    }

    /** <summary>An empty file gives an empty map.</summary> */
    void parseSumsEmpty()
    {
        QVERIFY(parseSums(QByteArray()).isEmpty());
        QVERIFY(parseSums(QByteArray("\n\n")).isEmpty());
    }

    /** <summary>Where a name appears twice, the later line wins.</summary> */
    void parseSumsLaterWins()
    {
        const QMap<QString, QByteArray> m = parseSums(sum('a') + "  one.zip\n" + sum('b') + " *one.zip\n");
        QCOMPARE(m.size(), 1);
        QCOMPARE(m.value(QStringLiteral("one.zip")), sum('b'));
    }

    /** <summary>A last line with no line ending is still read.</summary> */
    void parseSumsNoFinalNewline()
    {
        const QMap<QString, QByteArray> m = parseSums(sum('c') + "  one.zip");
        QCOMPARE(m.value(QStringLiteral("one.zip")), sum('c'));
    }

    /** <summary>A normal file list with both required files is safe.</summary> */
    void zipEntriesGood()
    {
        QVERIFY(zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin/draggables")}));
        QVERIFY(zipEntriesSafe({QStringLiteral("bin/"), QStringLiteral("bin/draggables"), QStringLiteral("share/"),
                                QStringLiteral("share/icon.svg"), QStringLiteral("install.sh")}));
    }

    /** <summary>Names that merely contain two dots inside a part are not dot dot parts.</summary> */
    void zipEntriesDotsInsideNames()
    {
        QVERIFY(zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin/draggables"), QStringLiteral("share/file..txt"),
                                QStringLiteral("share/..hidden")}));
    }

    /** <summary>An empty list is not safe.</summary> */
    void zipEntriesEmpty()
    {
        QVERIFY(!zipEntriesSafe(QStringList()));
    }

    /** <summary>Missing install.sh or bin/draggables is not safe.</summary> */
    void zipEntriesMissingRequired()
    {
        QVERIFY(!zipEntriesSafe({QStringLiteral("bin/draggables")}));
        QVERIFY(!zipEntriesSafe({QStringLiteral("install.sh")}));
        QVERIFY(!zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin/")}));
        QVERIFY(!zipEntriesSafe({QStringLiteral("share/icon.svg")}));
    }

    /** <summary>An absolute name anywhere in the list is not safe.</summary> */
    void zipEntriesAbsolute()
    {
        QVERIFY(!zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin/draggables"), QStringLiteral("/etc/passwd")}));
        QVERIFY(!zipEntriesSafe({QStringLiteral("/install.sh"), QStringLiteral("/bin/draggables")}));
    }

    /** <summary>A dot dot part anywhere in the list is not safe.</summary> */
    void zipEntriesDotDot()
    {
        const QStringList base{QStringLiteral("install.sh"), QStringLiteral("bin/draggables")};
        for (const char *bad : {"../x", "a/../b", "a/..", "..", "../"}) {
            QStringList l = base;
            l << QString::fromLatin1(bad);
            QVERIFY2(!zipEntriesSafe(l), bad);
        }
    }

    /** <summary>A backslash anywhere in the list is not safe.</summary> */
    void zipEntriesBackslash()
    {
        QVERIFY(!zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin/draggables"), QStringLiteral("a\\b")}));
        QVERIFY(!zipEntriesSafe({QStringLiteral("install.sh"), QStringLiteral("bin\\draggables")}));
    }

    /** <summary>The trusted constants name the project's own releases.</summary> */
    void constantsShape()
    {
        QVERIFY(QString::fromLatin1(kFeedUrl).startsWith(QStringLiteral("https://")));
        QVERIFY(QString::fromLatin1(kTrustedPrefix).startsWith(QStringLiteral("https://github.com/")));
        QCOMPARE(QString::fromLatin1(kSumsName), QStringLiteral("SHA256SUMS"));
    }
};

QTEST_GUILESS_MAIN(TstSpecUpdateRules)
#include "tst_spec_updaterules.moc"
