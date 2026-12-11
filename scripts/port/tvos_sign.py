"""Sign the tvOS app for the builder's own Apple TV (TV-004 Task 1, scripts/port/apple_tv_tv_004.md).

The Apple TV plan's decision 1 (self-build only) and TV-004's decisions 1 and 2. `make_profile`
has Xcode register the Apple TV and make a tvOS development profile with the account it already
has, by building scripts/port/tvos/profile/Profile.xcodeproj with -allowProvisioningUpdates;
nothing is installed. `sign` signs a bundle with the one Apple Development identity in the
keychain and the installed tvOS profile `choose_profile` picks, embedded as
embedded.mobileprovision with the entitlements it grants. The check app
(io.github.prizz.iron-sights.check) is the automated runs' copy, so that installing or
uninstalling it never touches the owner's saves. Only identity names, SHA-1s, the public
certificate's team and a profile's own fields are read; never a key or a password.
"""
import datetime
import hashlib
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from macos_build import run  # noqa: E402  (beside this file)

ROOT = Path(__file__).resolve().parents[2]
CHECK_SUFFIX = ".check"
PROFILE_FOLDERS = (Path.home() / "Library/Developer/Xcode/UserData/Provisioning Profiles",
                   Path.home() / "Library/MobileDevice/Provisioning Profiles")
PROFILE_PROJECT = Path(__file__).resolve().parent / "tvos/profile/Profile.xcodeproj"
PROFILE_WORK = ROOT / "build/tvos/profile"
PROFILE_SECONDS = 300
QUERY_SECONDS = 60
IDENTITY_LINE = re.compile(r'^\s*\d+\)\s+([0-9A-F]{40})\s+"Apple Development:', re.MULTILINE)
TEAM_FIELD = re.compile(r"OU\s*=\s*([A-Z0-9]{10})\b")


def check_id(bundle_id: str) -> str:
    """The check app's identifier for BUNDLE_ID (TV-004 decision 2)."""
    return bundle_id + CHECK_SUFFIX


def query(*args, data=None) -> str:
    """The standard output of a quick query, failing after QUERY_SECONDS."""
    return subprocess.run([str(arg) for arg in args], check=True, capture_output=True, text=True,
                          input=data, timeout=QUERY_SECONDS).stdout


def read_profile(path: Path) -> dict:
    """The provisioning profile at PATH, decoded from its signed envelope by `security cms`."""
    data = subprocess.run(["security", "cms", "-D", "-i", str(path)], check=True, capture_output=True,
                          timeout=QUERY_SECONDS).stdout
    return plistlib.loads(data)


def profile_problem(profile: dict, bundle_id: str, team: str, identity: str, maybe_device, now) -> str:
    """Why PROFILE cannot sign BUNDLE_ID with the identity whose certificate's SHA-1 is IDENTITY for
    the Apple TV MAYBE_DEVICE at NOW, or "" when it can."""
    name = profile.get("Name", "?")
    app_id = profile.get("Entitlements", {}).get("application-identifier", "")
    if "tvOS" not in profile.get("Platform", []):
        return f"{name!r} is not for tvOS"
    if app_id not in (f"{team}.{bundle_id}", f"{team}.*"):
        return f"{name!r} is for {app_id}"
    certificates = {hashlib.sha1(der).hexdigest().upper() for der in profile.get("DeveloperCertificates", [])}
    if identity.upper() not in certificates:
        return f"{name!r} is not for the signing certificate {identity}"
    if maybe_device and maybe_device not in profile.get("ProvisionedDevices", []):
        return f"{name!r} does not list the Apple TV {maybe_device}"
    if profile["ExpirationDate"] <= now:
        return f"{name!r} expired on {profile['ExpirationDate']:%Y-%m-%d}"
    return ""


def choose_profile(profiles: list, bundle_id: str, team: str, identity: str, maybe_device, now) -> dict:
    """The profile among PROFILES that signs BUNDLE_ID for TEAM with the identity IDENTITY on the
    Apple TV MAYBE_DEVICE (any device when None) at NOW: the exact app before a wildcard, then the
    latest expiry. Raises
    ValueError naming why each profile was refused."""
    problems = [profile_problem(profile, bundle_id, team, identity, maybe_device, now) for profile in profiles]
    usable = [profile for profile, problem in zip(profiles, problems) if not problem]
    if not usable:
        reasons = "; ".join(problems) or "no profiles found"
        raise ValueError(f"no tvOS profile signs {bundle_id}: {reasons}; run `tvos_build.py profile`")
    exact = f"{team}.{bundle_id}"
    return max(usable, key=lambda profile: (profile["Entitlements"]["application-identifier"] == exact,
                                            profile["ExpirationDate"]))


def entitlements(profile: dict, bundle_id: str) -> dict:
    """What PROFILE grants, as the app's signature claims it: a wildcard app identifier names the
    app."""
    granted = dict(profile["Entitlements"])
    team, _, app = granted["application-identifier"].partition(".")
    if app == "*":
        granted["application-identifier"] = f"{team}.{bundle_id}"
    return granted


def pick_identity(listing: str) -> str:
    """The SHA-1 of the one Apple Development identity in `security find-identity` LISTING."""
    found = IDENTITY_LINE.findall(listing)
    if len(found) != 1:
        raise ValueError(f"{len(found)} Apple Development identities in the keychain; TV-004 signs with one")
    return found[0]


def device_identity() -> str:
    """The SHA-1 of the builder's Apple Development identity (names and hashes only are read)."""
    return pick_identity(query("security", "find-identity", "-v", "-p", "codesigning"))


def team_of(subject: str) -> str:
    """The team in a certificate's SUBJECT: its organizational unit (the name's parenthesis is the
    member's own identifier, not the team's)."""
    match = TEAM_FIELD.search(subject)
    if match is None:
        raise ValueError(f"no team in the certificate's subject: {subject.strip()}")
    return match[1]


def device_team(identity: str) -> str:
    """The team of the Apple Development identity IDENTITY, from its public certificate."""
    listing = query("security", "find-certificate", "-a", "-Z", "-p", "-c", "Apple Development")
    for block in listing.split("SHA-1 hash: ")[1:]:
        if block.startswith(identity):
            pem = block[block.index("-----BEGIN CERTIFICATE-----"):]
            return team_of(query("openssl", "x509", "-noout", "-subject", data=pem))
    raise ValueError(f"no certificate for the identity {identity}")


def find_profile(bundle_id: str, identity: str, maybe_device) -> Path:
    """The path of the installed profile choose_profile picks for BUNDLE_ID."""
    paths = sorted(path for folder in PROFILE_FOLDERS if folder.is_dir()
                   for path in folder.iterdir() if path.suffix in (".mobileprovision", ".provisionprofile"))
    profiles = [read_profile(path) for path in paths]
    now = datetime.datetime.now(datetime.timezone.utc).replace(tzinfo=None)
    chosen = choose_profile(profiles, bundle_id, device_team(identity), identity, maybe_device, now)
    return paths[profiles.index(chosen)]


def sign(bundle: Path, identity: str, profile_path: Path) -> None:
    """Sign BUNDLE for the Apple TV with IDENTITY and the profile at PROFILE_PATH, embedded in it;
    the entitlements file is written beside the bundle, not in it."""
    bundle_id = plistlib.loads((bundle / "Info.plist").read_bytes())["CFBundleIdentifier"]
    profile = read_profile(profile_path)
    embedded = bundle / "embedded.mobileprovision"
    if profile_path.resolve() != embedded.resolve():
        shutil.copyfile(profile_path, embedded)
    granted = bundle.parent / (bundle.stem + ".entitlements")
    granted.write_bytes(plistlib.dumps(entitlements(profile, bundle_id)))
    run("codesign", "--force", "--sign", identity, "--entitlements", granted, "--timestamp=none", bundle)


def make_profile(device: str, bundle_id: str) -> Path:
    """TV-004 decision 1: have Xcode register the Apple TV DEVICE and make a tvOS development
    profile for BUNDLE_ID, by building the small project in scripts/port/tvos/profile with the
    account already in Xcode; nothing is installed. Returns the profile's path."""
    identity = device_identity()
    command = ["xcodebuild", "-project", PROFILE_PROJECT, "-scheme", "Profile", "-destination", f"id={device}",
               "-derivedDataPath", PROFILE_WORK, "-allowProvisioningUpdates",
               "-allowProvisioningDeviceRegistration", f"DEVELOPMENT_TEAM={device_team(identity)}",
               f"PRODUCT_BUNDLE_IDENTIFIER={bundle_id}", "build"]
    print("+ " + " ".join(str(arg) for arg in command), flush=True)
    subprocess.run([str(arg) for arg in command], check=True, timeout=PROFILE_SECONDS)
    path = find_profile(bundle_id, identity, device)
    profile = read_profile(path)
    print(f"{profile['Name']}: {', '.join(profile['Platform'])}, expires {profile['ExpirationDate']:%Y-%m-%d}")
    return path
