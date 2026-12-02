/**
 * <summary>
 * The rules behind the updater: reading version numbers, reading GitHub's
 * answer about the latest release, reading a SHA256SUMS file, telling how
 * the program was installed, and checking the list of files in a release
 * zip before it is unpacked. Text in and text out only, with no network and
 * no files, so it is tested without either.
 * </summary>
 * <remarks>
 * The updater itself (Updater.h) does the fetching, the hashing and the
 * installing, and asks these rules at every step. Anything that arrives
 * from the network is treated as untrusted: a release is only taken when
 * its page and every file it offers sit under the one trusted address, so a
 * changed or spoofed answer cannot point the updater at a file elsewhere.
 * The checksum file comes from the same release as the files it describes,
 * so a matching sum proves the file arrived whole, not who made it; the
 * trust is in HTTPS and in the release belonging to the project's own
 * GitHub repository. Releases are not signed. PLAN.md section 17.
 * </remarks>
 */
#pragma once

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace Draggables {
namespace UpdateRules {

/** <summary>Where the project's releases live. Every address the updater follows must start with this.</summary> */
inline constexpr const char *kTrustedPrefix = "https://github.com/c0def0rc0ffee/Draggables";
/** <summary>GitHub's address for the latest published release of the project, as JSON.</summary> */
inline constexpr const char *kFeedUrl = "https://api.github.com/repos/c0def0rc0ffee/Draggables/releases/latest";
/** <summary>The name of the checksum file each release carries.</summary> */
inline constexpr const char *kSumsName = "SHA256SUMS";

/** <summary>A version number of three parts, major.minor.build, as in the VERSION file.</summary> */
struct Version {
    /** <summary>The first part. -1 when the text did not read as a version.</summary> */
    int major = -1;
    /** <summary>The second part. -1 when the text did not read as a version.</summary> */
    int minor = -1;
    /** <summary>The third part. -1 when the text did not read as a version.</summary> */
    int build = -1;

    /** <summary>Whether this holds a real version.</summary> <returns>True when all three parts are 0 or more.</returns> */
    bool isValid() const { return major >= 0 && minor >= 0 && build >= 0; }
    /** <summary>The version as text.</summary> <returns>"1.6.0" for a valid version, empty for one that is not.</returns> */
    QString toString() const;
};

/**
 * <summary>Reads a version number.</summary>
 * <param name="text">Such as "1.6.0" or a release tag such as "v1.6.0".</param>
 * <returns>
 * The version, or an invalid one. Spaces round the text are ignored, and one
 * leading "v" or "V". Anything else makes it invalid: fewer or more than
 * three parts, an empty part, a sign, a letter or a suffix such as "-rc1",
 * or a part above 99999. "dev", which a build without a version shows, is
 * invalid. Leading noughts are read as the number ("03" is 3).
 * </returns>
 */
Version parseVersion(const QString &text);

/**
 * <summary>Orders two versions, major first, then minor, then build.</summary>
 * <param name="a">One version.</param>
 * <param name="b">The other.</param>
 * <returns>Below 0 when a is older, 0 when they are the same, above 0 when a is newer. Only meaningful for two valid versions.</returns>
 */
int compare(const Version &a, const Version &b);

/**
 * <summary>Whether a release should be offered to the user.</summary>
 * <param name="current">The running program's version, as text.</param>
 * <param name="latest">The latest release's version, as text or as a tag.</param>
 * <param name="skipped">A version the user said "Not this version" to, or empty.</param>
 * <returns>
 * True only when both read as versions, latest is newer than current, and
 * latest is not the skipped version. A skipped version stops being skipped
 * once a newer one than it comes out, because that newer one is not equal
 * to it. A development build showing "dev" is never offered anything.
 * </returns>
 */
bool shouldOffer(const QString &current, const QString &latest, const QString &skipped);

/** <summary>How the running program was installed, which decides how it can be updated.</summary> */
enum class InstallKind {
    /** <summary>From the .deb, at /usr/bin/draggables. Updated through the system's package tool, with the user's password.</summary> */
    Package,
    /** <summary>From the release zip's install script, under the user's own data folder. Updated in place with no password.</summary> */
    UserZip,
    /** <summary>Anything else: a development build, or a copy run from wherever it was unpacked. Never changed; the user is only told.</summary> */
    Other
};

/**
 * <summary>Tells how the program was installed from where it runs.</summary>
 * <param name="programPath">The running program's real path, with links resolved.</param>
 * <param name="dataHome">The user's data folder: XDG_DATA_HOME, or ~/.local/share when that is not set.</param>
 * <returns>
 * Package for exactly "/usr/bin/draggables". UserZip for exactly the
 * data folder followed by "/draggables/bin/draggables", compared after
 * tidying both paths (doubled or trailing slashes). Other for anything else,
 * and for UserZip's place when dataHome is empty or not absolute. A
 * development build, which dev/run.sh runs from the build folder under the
 * cache folder, is Other.
 * </returns>
 */
InstallKind installKind(const QString &programPath, const QString &dataHome);

/**
 * <summary>The Debian name for a processor, as release files are named.</summary>
 * <param name="cpuArch">What Qt reports, QSysInfo::currentCpuArchitecture(): such as "x86_64" or "arm64".</param>
 * <returns>"amd64" for "x86_64", "arm64" for "arm64", and empty for anything else, which means no .deb is looked for.</returns>
 */
QString debArch(const QString &cpuArch);

/** <summary>The release zip's file name for a version.</summary> <param name="version">The version.</param> <returns>Such as "draggables-v1.6.0.zip".</returns> */
QString zipName(const Version &version);

/**
 * <summary>The .deb's file name for a version.</summary>
 * <param name="version">The version.</param>
 * <param name="arch">The Debian processor name, from debArch().</param>
 * <returns>Such as "draggables_1.6.0_amd64.deb". Empty when arch is empty.</returns>
 */
QString debName(const Version &version, const QString &arch);

/** <summary>The latest release, as far as the updater needs it.</summary> */
struct Release {
    /** <summary>Read from the release's tag. Invalid when the answer was not usable.</summary> */
    Version version;
    /** <summary>The release's page on GitHub, for "Release notes".</summary> */
    QUrl page;
    /** <summary>The files it offers that sit under the trusted address, by file name.</summary> */
    QMap<QString, QUrl> files;

    /** <summary>Whether the answer was usable.</summary> <returns>True when the version is valid and the page is set.</returns> */
    bool isValid() const { return version.isValid() && page.isValid() && !page.isEmpty(); }
};

/**
 * <summary>Whether an address sits under a trusted one.</summary>
 * <param name="url">The address to check.</param>
 * <param name="prefix">The trusted address, such as kTrustedPrefix.</param>
 * <returns>
 * True when the address, as text, is the prefix followed by "/" and more.
 * The prefix itself, or the prefix running straight on into more letters
 * (".../Draggables-evil/..."), is not under it. An address with a user name,
 * a password, a query or a fragment never is, and nor is one containing
 * ".." as a path part.
 * </returns>
 */
bool isUnder(const QUrl &url, const QString &prefix);

/**
 * <summary>Reads GitHub's answer about the latest release.</summary>
 * <param name="json">The answer's body, as GitHub's releases API gives it.</param>
 * <param name="prefix">The trusted address: kTrustedPrefix, or a test server's.</param>
 * <returns>
 * The release, or an invalid one when the body is not a JSON object, the
 * release is a draft or a pre-release, its "tag_name" is not a version, or
 * its "html_url" is not under prefix + "/releases". Of its "assets", each a
 * "name" and a "browser_download_url", only those whose address is under
 * prefix + "/releases/download" are kept; a file name holding a slash, a
 * backslash or starting with a dot is dropped. Extra fields are ignored.
 * </returns>
 */
Release parseRelease(const QByteArray &json, const QString &prefix);

/**
 * <summary>Reads a SHA256SUMS file, as sha256sum writes it.</summary>
 * <param name="text">The file's contents.</param>
 * <returns>
 * Each file name with its sum, as 64 lower case hex characters. A line is a
 * sum of 64 hex characters in either case, then one space, then either a
 * second space or a "*", then the name; anything else, a blank line
 * included, is skipped. Line endings may be "\n" or "\r\n". Where a name
 * appears twice the later line wins.
 * </returns>
 */
QMap<QString, QByteArray> parseSums(const QByteArray &text);

/**
 * <summary>Whether a release zip's file list is safe to unpack and has what an install needs.</summary>
 * <param name="entries">The names in the zip, one per entry, as "unzip -Z1" lists them. Folders end in "/".</param>
 * <returns>
 * True when every name is relative (no leading "/"), holds no ".." part and
 * no backslash, and the list includes both "install.sh" and
 * "bin/draggables". An empty list is false.
 * </returns>
 */
bool zipEntriesSafe(const QStringList &entries);

/**
 * <summary>Whether a release zip's long listing shows only plain files and folders, and not too much once unpacked.</summary>
 * <param name="listing">What "unzip -Z" prints for the zip: a heading, one line per entry starting with its permissions, and a closing line of totals.</param>
 * <param name="maxUnpacked">The most bytes the files may come to once unpacked.</param>
 * <returns>
 * False when any entry line starts with anything but "-" (a plain file) or
 * "d" (a folder), which catches links ("l"), whose following entries could
 * otherwise be written through them to somewhere outside the unpacking
 * folder. False too when the closing line ("12 files, 2412760 bytes
 * uncompressed, ...") is missing or gives more than maxUnpacked bytes. The
 * heading lines, "Archive:" and "Zip file size:", are passed over.
 * </returns>
 */
bool zipListingSafe(const QString &listing, qint64 maxUnpacked);

/**
 * <summary>Whether a download may follow a redirect to an address.</summary>
 * <param name="to">Where the server sent it.</param>
 * <param name="trust">The trusted address in use: kTrustedPrefix, or a test server's.</param>
 * <returns>
 * True for HTTPS to github.com, api.github.com, objects.githubusercontent.com
 * or release-assets.githubusercontent.com, which is where GitHub sends its
 * downloads, with no user name or password in the address. True also for
 * an address on exactly the trusted address's scheme, host and port, which
 * is how a test server on this machine redirects. False for anything else.
 * </returns>
 */
bool redirectAllowed(const QUrl &to, const QString &trust);

} // namespace UpdateRules
} // namespace Draggables
