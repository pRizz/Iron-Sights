#!/usr/bin/env bash
# The RetroAchievements client (FORK-136, RA-001) at each pointer width:
# port_ra_core.c's rules, and port_ra_client.c with rcheevos against a
# stand-in server inside the test (scripts/port/test_ra_client.c). It checks
# the login by password and by token, the login file, casual mode on every
# request, one User-Agent, an unlock, and that a harness run reaches nothing;
# and, from test_ra_client_play.c (RA-003), port_ra_play.c's fair-play pause,
# pop-ups, unlock sound, rich presence and Suspend Point progress; and, from
# test_ra_client_menu.c (RA-004), the Account and Achievement List pages
# filled from rcheevos for the Options folder and the watch, a login from
# the menu, and the badges: fetched once, kept as files, decoded only at a
# load. No ROM and no network. The client is linked once more as an Apple TV
# build compiles it (GE_TVOS, RA-TV) for the name it gives its system.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-ra.XXXXXX)
trap 'rm -rf "$work"' EXIT
rc=port/third_party/rcheevos
# The files CMake's RCHEEVOS_SRC lists, with its three hashing switches.
rc_src="$rc/src/rc_client.c $rc/src/rc_compat.c $rc/src/rc_util.c $rc/src/rc_version.c
    $rc/src/rapi/rc_api_common.c $rc/src/rapi/rc_api_info.c $rc/src/rapi/rc_api_runtime.c $rc/src/rapi/rc_api_user.c
    $rc/src/rcheevos/alloc.c $rc/src/rcheevos/condition.c $rc/src/rcheevos/condset.c $rc/src/rcheevos/consoleinfo.c
    $rc/src/rcheevos/format.c $rc/src/rcheevos/lboard.c $rc/src/rcheevos/memref.c $rc/src/rcheevos/operand.c
    $rc/src/rcheevos/rc_validate.c $rc/src/rcheevos/richpresence.c $rc/src/rcheevos/runtime.c
    $rc/src/rcheevos/runtime_progress.c $rc/src/rcheevos/trigger.c $rc/src/rcheevos/value.c
    $rc/src/rhash/md5.c $rc/src/rhash/hash.c $rc/src/rhash/hash_rom.c"
# The build's identity, as CMake generates it.
mkdir -p "$work/gen"
cat > "$work/gen/port_buildinfo.h" <<'HEADER'
#define PORT_BUILD_NUMBER 934
#define PORT_BUILD_COMMIT "abc1234"
HEADER
widths=$(harness_widths)
for width in $widths; do
    rm -rf "$work/obj" "$work/run" "$work/harness" "$work/down" "$work/study" "$work/play" "$work/switch" \
        "$work/missions" "$work/menu"
    mkdir -p "$work/obj" "$work/run" "$work/harness" "$work/down" "$work/study" "$work/play" "$work/switch" \
        "$work/missions" "$work/menu"
    objects=()
    for source in $rc_src; do
        object="$work/obj/$(basename "$source" .c).o"
        "${CC:-gcc}" $(harness_flags "$width") $(harness_quiet_flags) -std=gnu99 -DRC_HASH_NO_DISC -DRC_HASH_NO_ZIP \
            -DRC_HASH_NO_ENCRYPTED -include port/src/port_ra_rcheevos_prefix.h -I"$rc/include" -I"$rc/src" \
            -c "$source" -o "$object"
        objects+=("$object")
    done
    # Large-file stat for the login store alone, as CMake gives it in a 32-bit
    # Linux build. The client is compiled as rcheevos is: its records hold a
    # time_t, so the two must agree on that type's size.
    "${CC:-gcc}" $(harness_flags "$width") -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64 \
        -std=gnu11 -Wall -Wextra -Werror -Iport/include -c port/src/port_ra_login.c -o "$work/obj/port_ra_login.o"
    # The study file (GE_RA_STUDY) reads rcheevos' internal records, so it
    # is compiled as rcheevos is; this harness is its only compile in CI.
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu99 -Wall -Wextra -Werror -DRC_HASH_NO_DISC -DRC_HASH_NO_ZIP \
        -DRC_HASH_NO_ENCRYPTED -Iport/include -I"$rc/include" -I"$rc/src" \
        -c port/src/port_ra_study.c -o "$work/obj/port_ra_study.o"
    "${CC:-gcc}" $(harness_flags "$width") -DGE_RA_STUDY=1 \
        -std=gnu11 -Wall -Wextra -Werror -Iport/include -I"$rc/include" -I"$work/gen" \
        -Iscripts/port scripts/port/test_ra_client.c scripts/port/test_ra_client_play.c \
        scripts/port/test_ra_client_menu.c scripts/port/test_ra_client_tvos.c \
        port/src/port_ra_client.c port/src/port_ra_core.c port/src/port_ra_memory.c \
        port/src/port_ra_report.c port/src/port_ra_play.c port/src/port_ra_fairplay.c port/src/port_ra_toast.c \
        port/src/port_ra_levels.c port/src/port_ra_console.c port/src/port_ra_menu.c port/src/port_ra_badges.c \
        port/src/port_ra_pages.c port/src/port_ra_badge_rules.c \
        "$work/obj/port_ra_login.o" "$work/obj/port_ra_study.o" "${objects[@]}" -lm -o "$work/test_ra_client"
    for run in "core" "password $work/run" "token $work/run" "harness $work/harness" "down $work/down" \
        "study $work/study" "play $work/play" "switch $work/switch" "missions $work/missions" \
        "menu $work/menu"; do
        # shellcheck disable=SC2086
        if ! "$work/test_ra_client" $run > "$work/log.txt" 2>&1; then
            cat "$work/log.txt"
            exit 1
        fi
    done
    # RA-TV: port_ra_client.c as an Apple TV build compiles it. Not on
    # Windows, whose builds have no portRaRealMs.
    case "$(uname -s)" in
        MINGW* | MSYS* | CYGWIN*) ;;
        *)
            mkdir -p "$work/tvos"
            "${CC:-gcc}" $(harness_flags "$width") -DGE_RA_STUDY=1 -DGE_TVOS=1 \
                -std=gnu11 -Wall -Wextra -Werror -Iport/include -I"$rc/include" -I"$work/gen" \
                -Iscripts/port scripts/port/test_ra_client.c scripts/port/test_ra_client_play.c \
                scripts/port/test_ra_client_menu.c scripts/port/test_ra_client_tvos.c \
                port/src/port_ra_client.c port/src/port_ra_core.c port/src/port_ra_memory.c \
                port/src/port_ra_report.c port/src/port_ra_play.c port/src/port_ra_fairplay.c port/src/port_ra_toast.c \
                port/src/port_ra_levels.c port/src/port_ra_console.c port/src/port_ra_menu.c port/src/port_ra_badges.c \
                port/src/port_ra_pages.c port/src/port_ra_badge_rules.c \
                "$work/obj/port_ra_login.o" "$work/obj/port_ra_study.o" "${objects[@]}" -lm -o "$work/test_ra_client_tvos"
            if ! "$work/test_ra_client_tvos" password "$work/tvos" > "$work/log.txt" 2>&1; then
                cat "$work/log.txt"
                exit 1
            fi
            rm -rf "$work/tvos"
            ;;
    esac
    echo "test_ra_client: PASS (${width}-bit)"
done
