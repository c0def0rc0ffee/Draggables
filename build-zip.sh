#!/usr/bin/env bash
# <summary>
# Build script for Draggables. See 00 Core (All Projects).md section 7.
#
#   ./build-zip.sh              bump the build number, gate, package, mirror
#   ./build-zip.sh --no-bump    same, keeping the current VERSION
#   ./build-zip.sh --skip-tests emergencies only, prints UNVERIFIED BUILD
# </summary>
# <remarks>
# Draggables is compiled, so this differs from a plain source project in three
# ways. The gate is a full release build with the unit tests run on it. The
# Dist stage is not a copy of the source tree but the compiled program with
# its install script. And the Dist folder gets a .deb and a SHA256SUMS file
# beside the zip. Nothing is compiled inside the project folder: the release
# build tree lives under the user's cache directory. Until a LICENSE file is
# chosen the zip carries none and no .deb is built, and the build says so.
#
# The version bump is written back only after everything has succeeded, so a
# failed build never eats a number. Names that must never ship are read from
# .git/info/exclude at run time and never written in here, because this script
# itself ships in the source zip. Both stages and both finished zips are
# checked against those patterns.
# </remarks>
set -euo pipefail

# ----------------------------------------------------------------------------
# STACK SECTION. This is the part to fill in per project.
# ----------------------------------------------------------------------------
PRODUCT="Draggables"           # names the output folders and the zips
SLUG="draggables"              # lowercase, used in zip filenames
KIND="app"                     # "web" for a Web folder, "app" for an App folder
USES_VITE="no"                 # "yes" adds the Vite folder to the chain
APACHE_NAME=""                 # docroot /var/www/html/<name>, empty for none: nothing is served

# <summary>
# The gate. Use whatever this project actually has.
# </summary>
# <returns>Non zero when any check fails, which stops the build.</returns>
# <remarks>
# Replace the refusal below with the project's real gate. Where there is no
# suite yet, use one of the fallbacks: something has to be able to fail. The
# template refuses until this is filled in, so a project can never ship with
# no gate at all (gold rule 12).
# </remarks>
# <remarks>
# For Draggables the gate and the build are one step: the release is
# configured with the version it is about to become, compiled, and the unit
# tests are run on that very build, so what is tested is what is packaged.
# </remarks>
run_tests() {
    build_release && ctest --test-dir "$release_dir" --output-on-failure
}

# <summary>Configures and compiles the release build outside the project folder.</summary>
# <returns>Non zero when configuring or compiling fails.</returns>
# <remarks>
# Uses the globals next (the version to stamp) and release_dir. Installs
# under /usr, which is where the .deb puts things; the zip's own install
# script ignores that prefix and installs for one user.
# </remarks>
build_release() {
    cmake -S "$root" -B "$release_dir" -G Ninja -Wno-dev \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
        -DDRAGGABLES_VERSION_OVERRIDE="$next" -DDRAGGABLES_BUILD_PHASE0=OFF >/dev/null \
        && cmake --build "$release_dir"
}

# <summary>Fails the build if a compiled file carries this machine's home path or name.</summary>
# <param name="$1">The compiled file to search.</param>
# <remarks>
# The house rules gate reads text files only, so a binary needs its own
# check. The home path and host name are taken from the machine at build time
# and never written here. The text is held whole and searched by the shell, not
# piped to grep -q: grep stops at the first match, which kills the program
# feeding it, and under pipefail that failure read as "nothing found". A file
# that cannot be read stops the build. tests/tst_leakgate.sh covers this.
# </remarks>
assert_binary_clean() {
    local file="$1" needle text
    text="$(strings "$file")" || die "$(basename "$file") could not be searched for a home path: refusing to package"
    for needle in "$HOME" "$(hostname)"; do
        [ -n "$needle" ] || continue
        if [[ "$text" == *"$needle"* ]]; then
            die "$(basename "$file") carries a home path or host name: refusing to package"
        fi
    done
}

# <summary>Fails the build if a zip holds a backslash path, a .git folder or node_modules.</summary>
# <param name="$1">The zip to list.</param>
# <remarks>
# The listing is held whole for the reason given at assert_binary_clean: piped
# to grep -q, a bad entry early in a very long listing read as none. A zip
# that cannot be listed stops the build. tests/tst_leakgate.sh covers this.
# </remarks>
assert_entries_clean() {
    local z="$1" list
    list="$(unzip -l "$z")" || die "$(basename "$z") could not be listed: refusing to package"
    if [[ "$list" == *\\* || "$list" == *.git/* || "$list" == *node_modules/* ]]; then
        die "bad entries in $z: backslashes, .git or node_modules"
    fi
}

# <summary>Fails the build if a .deb holds a locally excluded name, or one that looks like a secret.</summary>
# <param name="$1">The .deb to list.</param>
# <remarks>
# Uses the global local_patterns, matched against each part of each path as
# assert_zip_clean does, so a pattern with a wildcard works. The names come
# from the package's own tar, since dpkg-deb -c puts them after other columns
# and a name with a space in it could not be told apart. They are held whole
# for the reason given at assert_binary_clean. A package that cannot be listed
# stops the build. tests/tst_leakgate.sh covers this.
# </remarks>
assert_deb_clean() {
    local deb="$1" paths comp pat clean hits
    paths="$(dpkg-deb --fsys-tarfile "$deb" | tar -tf -)" || die "$(basename "$deb") could not be listed: refusing to package"
    while IFS= read -r comp; do
        for pat in "${local_patterns[@]}"; do
            clean="${pat%/}"; clean="${clean#/}"
            # shellcheck disable=SC2053
            [[ "$comp" == $clean ]] && die "locally excluded entry in the .deb: $comp"
        done
    done < <(tr '/' '\n' <<< "$paths" | sort -u)
    hits="$(command grep -iE 'cred|secret|passw|token|\.env|\.pem|\.key|sftp' <<< "$paths" || true)"
    [ -z "$hits" ] || { echo "$hits"; die "secret looking entries in the .deb"; }
}

# Stray files in the project folder: excluded from both zips, never deleted,
# and named on every build until the owner decides what to do with them
# (core section 7.2). Two one line text files left by a phase 0 probe defect,
# and a folder "b" with a CMake build tree, t.cpp and three ini files that a
# review agent left in the project root on 29/11/2026 against its brief; the
# build tree carries home paths. The same agent overwrote CMakeLists.txt,
# which was restored from the 1.0.2 source zip the same day.
STRAY=( "draggables-phase0-HttkBw.txt" "draggables-phase0-bjbMQQ.txt" "b" "t.cpp" "x.ini" "y.ini" "z.ini" )

# Runtime files that must never reach the Dist zip or a mirror, because the
# server owns them. A stale upload of one of these zeroed a live site once.
SERVER_OWNED=( )               # e.g. "data/stats.json" "uploads"

# Files exempted from the house rules gate, each one reviewed. Keep this short.
# --allow-ip exempts a file from the address check only and is the safer choice.
ALLOW=( )                      # e.g. --allow "api/token.php" --allow-ip "vendor/lib/SMTP.php"
# ----------------------------------------------------------------------------

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$root"

bump=1; skip_tests=0
for arg in "$@"; do
    case "$arg" in
        --no-bump)    bump=0 ;;
        --skip-tests) skip_tests=1 ;;
        *) echo "unknown flag: $arg" >&2; exit 1 ;;
    esac
done

# <summary>Prints an error to stderr and stops the build with exit 1.</summary>
# <param name="$*">The message.</param>
# <remarks>The EXIT trap still runs, so the temporary stages are cleaned up.</remarks>
die()  { echo "ERROR: $*" >&2; exit 1; }

# <summary>Prints a warning to stderr and carries on.</summary>
# <param name="$*">The message.</param>
warn() { echo "WARNING: $*" >&2; }

for tool in rsync zip unzip python3; do
    command -v "$tool" >/dev/null || die "$tool not found: sudo apt install $tool"
done
for tool in cmake ninja strings strip sha256sum dpkg-deb dpkg-shlibdeps fakeroot gzip; do
    command -v "$tool" >/dev/null || die "$tool not found: run dev/install-build-deps.sh with sudo, or install the package that provides it"
done
release_dir="${XDG_CACHE_HOME:-$HOME/.cache}/$SLUG/release"
for stray in "${STRAY[@]}"; do
    [ -e "$stray" ] && warn "stray file left in place and kept out of both zips: $stray"
done
[ "$USES_VITE" = "yes" ] && { command -v npm >/dev/null || die "npm not found"; }

[ -f VERSION ] || die "no VERSION file"
version="$(tr -d '[:space:]' < VERSION)"
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "VERSION is not major.minor.build: $version"
if [ "$bump" = 1 ]; then
    next="${version%.*}.$(( ${version##*.} + 1 ))"
else
    next="$version"
fi
echo "Building $PRODUCT v$next"

# 1. Gate --------------------------------------------------------------------
if [ "$skip_tests" = 1 ]; then
    warn "UNVERIFIED BUILD: tests skipped"
else
    run_tests || die "tests failed: not packaging"
fi

# 2. Stage -------------------------------------------------------------------
stage="$(mktemp -d)"; src_stage="$(mktemp -d)"
trap 'rm -rf "$stage" "$src_stage"' EXIT

# Local-only exclusions are kept in .git/info/exclude, not here and not in
# .gitignore, because this script and .gitignore both ship in the source zip
# and a published file must not carry those names. Read them at build time so
# the zips match what git ignores. No patterns means the protection is gone,
# so the build stops rather than packaging without it.
local_excludes=()
local_patterns=()
if [ -f "$root/.git/info/exclude" ]; then
    while IFS= read -r line || [[ -n "$line" ]]; do
        line="${line%$'\r'}"
        [[ -z "${line// }" || "$line" == \#* ]] && continue
        # The checks below match one name at a time, so a pattern they cannot
        # verify is refused rather than trusted to rsync alone.
        stripped="${line%/}"; stripped="${stripped#/}"
        case "$stripped" in
            */*|'!'*|*'**'*) die "unverifiable pattern in .git/info/exclude ($line): use a single name, no slash, '!' or '**'" ;;
        esac
        local_excludes+=(--exclude="$line")
        local_patterns+=("$line")
    done < "$root/.git/info/exclude"
fi
[[ ${#local_patterns[@]} -gt 0 ]] || die "no local exclude patterns found: refusing to package"

# <summary>
# Fails the build if anything in a staged tree matches a .git/info/exclude
# pattern.
# </summary>
# <param name="$1">The staged folder to check.</param>
# <remarks>
# Fail closed. An exclusion that silently stopped working is the whole risk
# here, so check the staged trees rather than trusting the patterns above.
# Matching is by name anywhere in the tree, which is why the reader above
# refuses patterns with a slash in the middle.
# </remarks>
assert_local_excluded() {
    local dir="$1" pat clean
    for pat in "${local_patterns[@]}"; do
        clean="${pat%/}"; clean="${clean#/}"
        if [ -n "$(find "$dir" -name "$clean" -print -quit 2>/dev/null)" ]; then
            die "a locally excluded entry reached the stage ($clean): refusing to package"
        fi
    done
}

# <summary>
# Fails the build if any entry in a finished zip matches a .git/info/exclude
# pattern.
# </summary>
# <param name="$1">Path to the zip to check.</param>
# <remarks>
# Second line of defence after assert_local_excluded on the stages: this checks
# what actually shipped, one path component at a time, so a match in a
# subfolder still fails. Patterns with a slash in the middle never get here:
# the reader above refuses them.
# </remarks>
assert_zip_clean() {
    local z="$1" entry comp pat clean
    local -a parts
    while IFS= read -r entry; do
        IFS='/' read -ra parts <<< "$entry"
        for comp in "${parts[@]}"; do
            for pat in "${local_patterns[@]}"; do
                clean="${pat%/}"; clean="${clean#/}"
                # shellcheck disable=SC2053
                [[ "$comp" == $clean ]] && die "locally excluded entry in $(basename "$z"): $entry"
            done
        done
    done < <(zipinfo -1 "$z")
    return 0
}

# Exclusions come from two places: .gitignore for ordinary files, and
# .git/info/exclude (read above) for the names that must never be written in a
# tracked file. Everything below is in addition to both.
exclude=( --exclude='.git/' --exclude='node_modules/'
          --exclude="$PRODUCT Dist/" --exclude="$PRODUCT Git/" --exclude="$PRODUCT Web/"
          --exclude="$PRODUCT App/" --exclude="$PRODUCT Vite/" )
for stray in "${STRAY[@]}"; do exclude+=( --exclude="/$stray" ); done
[ -f .gitignore ] && exclude+=( --exclude-from=.gitignore )

# rsync does not understand gitignore's "!" negation, so anything .gitignore
# re-includes has to be named as an --include BEFORE the excludes, first match
# winning. A committed *.example.* template must reach the Git zip because a
# fresh deploy needs it, and must NOT reach the Dist zip, where it is
# housekeeping. So the include goes on the source stage only.
keep=( --include='*.example' --include='*.example.*' )

# The Git zip is the whole source tree. Scripts keep their run permission,
# which the template's blanket F644 would strip.
rsync -a --chmod=D755,F644 "${local_excludes[@]}" "${keep[@]}" "${exclude[@]}" ./ "$src_stage/"
find "$src_stage" -type f \( -name '*.sh' -o -name 'check_house_rules.py' \) -exec chmod 755 {} +
# The source carries the version it is being released as. The VERSION file in
# the working tree is only moved on at the very end.
echo "$next" > "$src_stage/VERSION"
assert_local_excluded "$src_stage"

# The Dist zip is runtime files only.
dist_exclude=( "${exclude[@]}"
    --exclude='README.md' --exclude='CHANGELOG.md'
    --exclude='VERSION' --exclude='.gitignore'
    --exclude='.gitattributes' --exclude='build-zip.sh' --exclude='*.example.*'
    --exclude='docs/' --exclude='deploy/' --exclude='dev/' --exclude='tests/'
    --exclude='tools/' --exclude='_dev_*' --exclude='_START HERE.md'
    --exclude='new-project.sh' )
for owned in "${SERVER_OWNED[@]}"; do dist_exclude+=( --exclude="$owned" ); done

if [ "$USES_VITE" = "yes" ]; then
    vite_stage="$(mktemp -d)"
    npm run build -- --outDir "$vite_stage" --emptyOutDir || die "vite build failed"
    rm -rf "$PRODUCT Vite"; mkdir -p "$PRODUCT Vite"
    rsync -a --chmod=D755,F644 "$vite_stage/" "$PRODUCT Vite/"
    rm -rf "$vite_stage"
    rsync -a --chmod=D755,F644 "$PRODUCT Vite/" "$stage/"
    assert_local_excluded "$stage"
elif [ "$KIND" = "app" ]; then
    # A compiled application: the Dist stage is the program and what it needs
    # to be installed for one user, not a copy of the source tree.
    [ "$skip_tests" = 1 ] && { build_release || die "release build failed"; }
    mkdir -p "$stage/bin" "$stage/share/$SLUG"
    # The program is taken from an install, not from the build tree: CMake
    # rewrites the library search path at install time, so a copy from the
    # build tree is a slightly different file from the one in the .deb. The
    # zip and the .deb must carry the very same program.
    zip_root="$(mktemp -d)"
    trap 'rm -rf "$stage" "$src_stage" "$zip_root"' EXIT
    DESTDIR="$zip_root" cmake --install "$release_dir" --strip >/dev/null || die "cmake install failed"
    install -m 755 "$zip_root/usr/bin/$SLUG" "$stage/bin/$SLUG"
    assert_binary_clean "$stage/bin/$SLUG"
    install -m 644 data/draggables.desktop.in "$stage/share/$SLUG/draggables.desktop.in"
    # The icon, from the same install as the program, where install.sh looks for
    # it and where a system install would put it.
    mkdir -p "$stage/share/icons/hicolor/scalable/apps"
    install -m 644 "$zip_root/usr/share/icons/hicolor/scalable/apps/$SLUG.svg" "$stage/share/icons/hicolor/scalable/apps/$SLUG.svg"
    install -m 755 data/install.sh "$stage/install.sh"
    licensed=0
    if [ -f LICENSE ]; then
        install -m 644 LICENSE "$stage/LICENSE"
        licensed=1
    else
        warn "UNLICENSED: no LICENSE file, so the zip carries none and no .deb is built. Not for publishing."
    fi
    stamped="$(QT_QPA_PLATFORM=offscreen "$stage/bin/$SLUG" --version 2>/dev/null | awk '{print $NF}')"
    [ "$stamped" = "$next" ] || die "the program reports version '$stamped', expected $next"
    assert_local_excluded "$stage"
else
    rsync -a --chmod=D755,F644 "${local_excludes[@]}" "${dist_exclude[@]}" ./ "$stage/"
    assert_local_excluded "$stage"
fi

# 3. House rules gate --------------------------------------------------------
python3 tools/check_house_rules.py "$stage" "${ALLOW[@]}" || die "house rules gate failed"
python3 tools/check_house_rules.py "$src_stage" "${ALLOW[@]}" || die "house rules gate failed"

# 4. Package -----------------------------------------------------------------
mkdir -p "$PRODUCT Dist" "$PRODUCT Git"
dist_zip="$root/$PRODUCT Dist/$SLUG-v$next.zip"
git_zip="$root/$PRODUCT Git/$SLUG-v$next-src.zip"
rm -f "$dist_zip" "$git_zip"
( cd "$stage"     && zip -qr "$dist_zip" . -x '.git/*' )
( cd "$src_stage" && zip -qr "$git_zip"  . -x '.git/*' )

# 4b. The .deb ---------------------------------------------------------------
# Built from the same compiled program as the zip, installed under /usr, and
# only once a licence has been chosen, because a package carries a copyright
# file that names it. The library dependencies are worked out from the binary
# itself; the QML modules it loads at run time and the Wayland platform plugin
# cannot be, so those are named by hand and must be kept in step with the
# imports in src/qml.
deb_file=""
if [ "$KIND" = "app" ] && [ "$licensed" = 1 ]; then
    deb_root="$(mktemp -d)"; deb_work="$(mktemp -d)"
    trap 'rm -rf "$stage" "$src_stage" "${zip_root:-}" "$deb_root" "$deb_work"' EXIT
    DESTDIR="$deb_root" cmake --install "$release_dir" --strip >/dev/null || die "cmake install failed"
    assert_binary_clean "$deb_root/usr/bin/$SLUG"
    cmp -s "$deb_root/usr/bin/$SLUG" "$stage/bin/$SLUG" || die "the program in the .deb is not the same file as the one in the zip"
    # The changelog and the copyright file travel with the package, in the
    # place Debian keeps them. The copyright file names the licence and points
    # at the system's own copy of its text, as Debian packages do.
    mkdir -p "$deb_root/usr/share/doc/$SLUG"
    gzip -9n -c CHANGELOG.md > "$deb_root/usr/share/doc/$SLUG/changelog.gz"
    cat > "$deb_root/usr/share/doc/$SLUG/copyright" <<COPYRIGHT
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: $PRODUCT

Files: *
Copyright: 2026 c0def0rc0ffee
License: GPL-3
 This program is free software: you can redistribute it and/or modify it
 under the terms of the GNU General Public License, version 3, as published
 by the Free Software Foundation.
 .
 This program is distributed in the hope that it will be useful, but WITHOUT
 ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 more details.
 .
 On Debian systems the full text of the GNU General Public License version 3
 is in /usr/share/common-licenses/GPL-3.
COPYRIGHT
    chmod 644 "$deb_root/usr/share/doc/$SLUG/changelog.gz" "$deb_root/usr/share/doc/$SLUG/copyright"
    arch="$(dpkg --print-architecture)"
    mkdir -p "$deb_work/debian"
    printf 'Source: %s\n\nPackage: %s\nArchitecture: %s\n' "$SLUG" "$SLUG" "$arch" > "$deb_work/debian/control"
    shlibs="$( cd "$deb_work" && dpkg-shlibdeps -O "$deb_root/usr/bin/$SLUG" 2>/dev/null | sed -n 's/^shlibs:Depends=//p' )"
    [ -n "$shlibs" ] || die "could not work out the .deb's library dependencies"
    mkdir -p "$deb_root/DEBIAN"
    cat > "$deb_root/DEBIAN/control" <<CONTROL
Package: $SLUG
Version: $next
Architecture: $arch
Maintainer: c0def0rc0ffee <c0def0rc0ffee@users.noreply.github.com>
Section: x11
Priority: optional
Installed-Size: $(du -sk "$deb_root/usr" | cut -f1)
Depends: $shlibs, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-window, qml6-module-qtquick-dialogs, qml6-module-org-kde-layershell, qt6-wayland
Recommends: plasma-workspace
Description: Titled boxes on the desktop, each showing one folder
 Puts titled, shaded boxes on the KDE Plasma desktop, each showing the files
 of one folder as icons. Files are dragged between boxes and in from the file
 manager; boxes are moved, resized and rolled up to their title bar, and the
 whole set is hidden and shown with one command. For Plasma 6 in a Wayland
 session.
CONTROL
    find "$deb_root" -type d -exec chmod 755 {} +
    deb_file="$root/$PRODUCT Dist/${SLUG}_${next}_${arch}.deb"
    rm -f "$deb_file"
    fakeroot dpkg-deb --root-owner-group --build "$deb_root" "$deb_file" >/dev/null || die "dpkg-deb failed"
fi

# 5. Mirrors -----------------------------------------------------------------
case "$KIND" in
    web) local_copy="$PRODUCT Web" ;;
    app) local_copy="$PRODUCT App" ;;
    *)   die "KIND must be web or app" ;;
esac
mkdir -p "$local_copy"
rsync -a --delete "$stage/" "$local_copy/"
echo "Mirrored: $local_copy"

if [ -n "$APACHE_NAME" ]; then
    docroot="/var/www/html/$APACHE_NAME"
    if [ -d "$docroot" ] && [ -w "$docroot" ]; then
        protect=(); for owned in "${SERVER_OWNED[@]}"; do protect+=( --exclude="$owned" ); done
        rsync -rlt --delete "${protect[@]}" "$stage/" "$docroot/"
        echo "Mirrored: $docroot"
    else
        warn "$docroot missing or not writable: run deploy/setup-apache.sh with sudo"
    fi
fi

# 6. Verify ------------------------------------------------------------------
echo
for z in "$dist_zip" "$git_zip"; do
    unzip -t "$z" >/dev/null || die "corrupt zip: $z"
    assert_zip_clean "$z"
    assert_entries_clean "$z"
    hits="$(unzip -l "$z" | grep -iE 'cred|secret|passw|token|\.env|\.pem|\.key|sftp' | grep -viE 'example|AuthToken|PasswordSec' || true)"
    [ -n "$hits" ] && { echo "$hits"; die "secret looking entries in $z"; }
    echo "Built: $(basename "$z") ($(du -k "$z" | cut -f1) KB, $(unzip -l "$z" | tail -1 | awk '{print $2}') entries)"
done

# The .deb, when built: it must list the program and its launcher entry, name
# the version being built, and carry none of the names that must never ship.
if [ -n "$deb_file" ]; then
    deb_list="$(dpkg-deb -c "$deb_file")"
    echo "$deb_list" | command grep -q "\./usr/bin/$SLUG\$" || die ".deb does not contain /usr/bin/$SLUG"
    echo "$deb_list" | command grep -q "\./usr/share/applications/$SLUG.desktop\$" || die ".deb does not contain its launcher entry"
echo "$deb_list" | command grep -q "\./usr/share/icons/hicolor/scalable/apps/$SLUG.svg\$" || die ".deb does not contain its icon"
    [ "$(dpkg-deb -f "$deb_file" Version)" = "$next" ] || die ".deb version does not match $next"
    assert_deb_clean "$deb_file"
    echo "Built: $(basename "$deb_file") ($(du -k "$deb_file" | cut -f1) KB, $(echo "$deb_list" | command grep -vc '/$') files)"
fi

# Checksums for every artefact in the Dist folder, earlier versions included,
# so that an older zip or .deb kept there is never left without one.
( cd "$PRODUCT Dist" && find . -maxdepth 1 -type f \( -name '*.zip' -o -name '*.deb' \) -printf '%f\n' | sort | xargs -d '\n' sha256sum > "SHA256SUMS" )
echo "Wrote: $PRODUCT Dist/SHA256SUMS"

# 7. Persist the bump only now that everything worked ------------------------
if [ "$bump" = 1 ]; then
    echo "$next" > VERSION
    [ -f package.json ] && python3 - "$next" <<'PY'
import json, sys, pathlib
p = pathlib.Path("package.json"); d = json.loads(p.read_text())
d["version"] = sys.argv[1]
p.write_text(json.dumps(d, indent=2) + "\n")
PY
    echo "VERSION now $next"
fi
echo "Done."
