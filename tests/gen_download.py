"""验证 build.sh 中 HareParse 固定版本下载的成功、失败与清理路径。"""
import io
import os
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest.mock import patch
import urllib.error
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = (ROOT / "build.sh").read_text(encoding="utf-8")
GEN = (ROOT / "gen.sh").read_text(encoding="utf-8")
# 版本号只在 build.sh 维护，测试跟着它走，避免两处各写一份再次漂移。
VERSION = re.search(r"^harp_version=([0-9]+\.[0-9]+\.[0-9]+)$", BUILD, re.M).group(1)
# 只取 harp_download_zip 里那一段 Python，别误抓后面的源码构建下载。
ZIP_SECTION = BUILD.split("harp_download_zip() {", 1)[1].split("\nharp_build_from_source() {", 1)[0]
DOWNLOAD = ZIP_SECTION.split("<<'PY'\n", 1)[1].split("\nPY\n", 1)[0]
GITHUB = (
    "https://github.com/rabbitc999/HareParse/releases/download/v%s/"
    "HareParse-%s-win64.zip" % (VERSION, VERSION)
)


def release_zip(name="HareParse.exe", content=b"MZfake"):
    """造一个只含目标文件的发行包。"""
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as archive:
        archive.writestr(name, content)
    return buffer.getvalue()


class DownloadTests(unittest.TestCase):
    """在隔离目录执行 build.sh 中实际的下载代码。"""

    def run_download(self, response, expected=None, content=b"MZfake"):
        """模拟下载并检查只在内容有效时替换生成器。"""
        previous = Path.cwd()
        with tempfile.TemporaryDirectory(prefix="lepus-generator-") as directory:
            try:
                root = Path(directory)
                os.chdir(root)
                target = root / "harp"
                target.mkdir()
                executable = target / "HareParse.exe"
                executable.write_bytes(b"MZprevious")
                if isinstance(response, Exception):
                    arguments = {"side_effect": response}
                else:
                    arguments = {"return_value": io.BytesIO(response)}
                with patch("urllib.request.urlopen", **arguments) as request, \
                     patch.object(sys, "argv", ["-", VERSION, str(target)]):
                    if expected is None:
                        exec(compile(DOWNLOAD, "build.sh:download", "exec"), {})
                    else:
                        with self.assertRaisesRegex(SystemExit, expected):
                            exec(compile(DOWNLOAD, "build.sh:download", "exec"), {})
                    self.assertEqual([call.args[0] for call in request.call_args_list], [GITHUB])
                    self.assertTrue(all(call.kwargs == {"timeout": 120} for call in request.call_args_list))
                saved = b"MZprevious" if expected else content
                self.assertEqual(executable.read_bytes(), saved)
            finally:
                os.chdir(previous)

    def test_gen_sh_has_no_download(self):
        """gen.sh 不再自带下载，版本只在 build.sh 维护。"""
        self.assertNotIn("urllib.request", GEN)
        self.assertNotIn("<<'PY'", GEN)

    def test_pinned_version(self):
        """下载地址跟随 build.sh 的固定版本，不写死也不跟随 latest。"""
        self.assertRegex(VERSION, r"^\d+\.\d+\.\d+$")
        self.assertIn("/v%s/" % VERSION, GITHUB)
        self.assertNotIn("latest", GITHUB)

    def test_latest_release(self):
        """有效 zip 解压出目标文件。"""
        self.run_download(release_zip())

    def test_network_failure(self):
        """网络失败时保留旧文件。"""
        self.run_download(urllib.error.URLError("offline"), "下载 HareParse 失败")

    def test_html_response(self):
        """伪装成 zip 的网页不能覆盖生成器。"""
        self.run_download(b"<html>error</html>", "下载 HareParse 失败")

    def test_missing_executable(self):
        """包里没有 HareParse.exe 时保留旧文件。"""
        self.run_download(release_zip("readme.txt", b"nope"), "下载 HareParse 失败")


if __name__ == "__main__":
    unittest.main()
