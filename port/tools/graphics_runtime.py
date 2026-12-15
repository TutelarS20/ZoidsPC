"""Download only pinned Windows SDKs and publish verified runtime files."""
import hashlib
from pathlib import Path
import shutil
import tempfile
import urllib.request
import zipfile

PACKAGES = {
    'fsr': ('GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/releases/download/v1.1.4/FidelityFX-SDK-v1.1.4.zip', 470858939,
            '0216556bfb0e243cec30004a2a98d38f4e3f7406cb7938e3c1b85c758e95d952', 'PrebuiltSignedDLL/', {
        'amd_fidelityfx_vk.dll': 'a1624cc4238fef046f30c4d80ce3f47be63fc5f5373f49e3ee9edb9960f54c78'}),
    'xess': ('intel/xess/releases/download/v2.1.1/XeSS_SDK_2.1.1.zip', 91757361,
             'afbcd939160cbd7c5c6db4c4c6f79cab482492be23582b938f280d94561c9d40', 'bin/', {
        'libxess.dll': '251659dd84a3e84de67c886a4186e01f3eca49b00641906fe38bb6b807e5d5b7'}),
    'dlss': ('NVIDIA-RTX/Streamline/releases/download/v2.14.16/streamline-sdk-v2.14.16.zip', 276016170,
             '32041e51db0cab709a271b72a352281b690c2abbd669a827809401a5dd23956b', 'bin/x64/', {
        'sl.common.dll': '38eea3b4209afc455636ea372b5933d65fcc13becec6c84d101dcfc4d8648f75',
        'sl.dlss.dll': '18871eea87c90345da97d8109faa81ea7d5840e8d99b51b55b0e46cfa177f84e',
        'nvngx_dlss.dll': 'd00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e',
        'sl.interposer.dll': 'b1d7395aebd7b9722841d64dcf7433680020b6a8e421f851c16d5ba0c2182edf'}),
}


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def download(url, size, target):
    received = 0
    with urllib.request.urlopen("https://github.com/" + url, timeout=45) as response, target.open("xb") as out:
        while chunk := response.read(1024 * 1024):
            received += len(chunk)
            if received > size:
                raise ValueError("Unexpected download size")
            out.write(chunk)
            print("PROGRESS", f"{received}/{size}", flush=True)
    if received != size:
        raise ValueError("Incomplete download")


def install(key, folder):
    url, size, expected, prefix, files = PACKAGES[key]
    pending = []
    for name, checksum in files.items():
        dest = folder / name
        if dest.is_symlink() or (dest.exists() and digest(dest) != checksum):
            raise ValueError(f"Back up and move the existing {name} before installing this version.")
        if not dest.exists():
            pending.append(name)
    if not pending:
        return
    if shutil.disk_usage(folder).free < size + 128 * 1024**2:
        raise OSError("Not enough space for the SDK and runtime.")
    with tempfile.TemporaryDirectory(dir=folder, prefix=".zoids-sdk-") as tmp:
        work = Path(tmp)
        archive = work / "sdk.zip"
        download(url, size, archive)
        if digest(archive) != expected:
            raise ValueError("SDK checksum mismatch")
        with zipfile.ZipFile(archive) as sdk:
            for name in pending:
                with sdk.open(prefix + name) as source, (work / name).open("xb") as out:
                    shutil.copyfileobj(source, out)
                if digest(work / name) != files[name]:
                    raise ValueError(f"Checksum mismatch for {name}")
        # Windows rename refuses existing targets. Publish the DLSS loader last.
        published = []
        try:
            for name in pending:
                (work / name).rename(folder / name)
                published.append(name)
        except OSError:
            for name in reversed(published):
                path = folder / name
                if path.is_file() and digest(path) == files[name]:
                    path.unlink()
            raise


def main(key, folder):
    try:
        install(key, folder)
        return 0
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
        print("ERROR", exc, flush=True)
        return 1
