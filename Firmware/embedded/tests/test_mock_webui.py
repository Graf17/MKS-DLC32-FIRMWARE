import gzip
import http.server
import shutil
import subprocess
import tempfile
import threading
import unittest
from pathlib import Path


EMBEDDED_DIR = Path(__file__).resolve().parents[1]
PAGE_PATH = EMBEDDED_DIR.parent / "Grbl_Esp32" / "data" / "index.html.gz"
PATCH_PATH = EMBEDDED_DIR / "german-ui-patch.js"
PATCH_MARKER = '<script id="mks-german-ui-enhancements">'

MOCK_BROWSER_TEST = r"""
window.onload = function () {
    var checks = {};
    window.__mockChecks = checks;
    localStorage.removeItem(LAN_KEY);
    window.startSocket = function () {};
    checks.controllerIdentification = getFWdata(
        "FW version:1.1h # FW target:grbl-embedded # FW HW:Direct SD " +
        "# primary sd:/sd # secondary sd:none # authentication:no " +
        "# webcommunication:Sync:81:127.0.0.1 # hostname:mock-dlc32 # axis:3"
    );

    document.getElementById("main_ui").style.display = "block";
    document.getElementById("languagetablink").click();
    document.getElementById("lanbtnde").click();
    checks.germanSelected = document.documentElement.lang === "de";
    checks.germanMenu = document.getElementById("maintablink")
        .innerText.indexOf("Steuerung") >= 0;
    checks.germanSaved = get_localdata(LAN_KEY) === "de";
    checks.germanButtonActive = document.getElementById("lanbtnde")
        .className.indexOf("active") >= 0;

    document.getElementById("lanbtnen").click();
    checks.englishSwitch = document.documentElement.lang === "en" &&
        document.getElementById("maintablink").innerText.indexOf("Control") >= 0;

    store_localdata(LAN_KEY, "unsupported");
    autoLanguage();
    checks.unsupportedLanguageFallback =
        document.documentElement.lang === "en" &&
        document.getElementById("lanbtnen").className.indexOf("active") >= 0;

    var languageButtons = document.getElementById("languagebtns");
    checks.mobileWrap =
        window.getComputedStyle(languageButtons).flexWrap === "wrap";
    var groupBounds = languageButtons.getBoundingClientRect();
    checks.mobileButtonsFit = Array.prototype.every.call(
        languageButtons.getElementsByClassName("lanbtn"),
        function (button) {
            var bounds = button.getBoundingClientRect();
            return bounds.width > 0 &&
                bounds.left >= groupBounds.left - 1 &&
                bounds.right <= groupBounds.right + 1;
        }
    );
    checks.noBrowserErrors = window.__mockUiErrors.length === 0;
    checks.onloadCompleted = true;

    var failed = Object.keys(checks).filter(function (key) {
        return !checks[key];
    });
    var result = document.createElement("pre");
    result.id = "mock-test-result";
    result.textContent = JSON.stringify({ checks: checks, failed: failed });
    document.body.appendChild(result);
};
"""


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, _format, *_args):
        pass


class MockWebUITest(unittest.TestCase):
    def test_browser_language_flow_with_mock_controller(self):
        chromium = shutil.which("chromium") or shutil.which("chromium-browser")
        if not chromium:
            self.skipTest("Chromium is not installed")

        page = gzip.decompress(PAGE_PATH.read_bytes()).decode("utf-8")
        patch = PATCH_PATH.read_text(encoding="utf-8")
        self.assertIn(PATCH_MARKER + "\n" + patch, page)
        body_start = page.index("<body")
        body_end = page.index(">", body_start) + 1
        page = page[:body_end] + (
            '<script>'
            'window.__mockUiErrors = [];'
            'window.addEventListener("error", function (event) {'
            'window.__mockUiErrors.push(event.message);'
            '});'
            'window.addEventListener("load", function () {'
            'setTimeout(function () {'
            'if (!document.getElementById("mock-test-result")) {'
            'var result = document.createElement("pre");'
            'result.id = "mock-test-result";'
            'var checks = window.__mockChecks || {};'
            'var failed = Object.keys(checks).filter(function (key) {'
            'return !checks[key];'
            '});'
            'result.textContent = JSON.stringify({'
            'checks: checks, failed: failed, errors: window.__mockUiErrors'
            '});'
            'document.body.appendChild(result);'
            '}'
            '}, 500);'
            '});'
            "</script>"
        ) + page[body_end:]
        page = page.replace(
            "</body>",
            '<script id="mock-controller-test">\n'
            + MOCK_BROWSER_TEST
            + "\n</script>\n</body>",
            1,
        )

        with tempfile.TemporaryDirectory(prefix="mks-webui-test-") as temp_dir:
            root = Path(temp_dir)
            (root / "index.html").write_text(page, encoding="utf-8")
            profile = root / "chromium-profile"

            handler = lambda *args, **kwargs: QuietHandler(
                *args, directory=temp_dir, **kwargs
            )
            server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
            server_thread = threading.Thread(target=server.serve_forever)
            server_thread.daemon = True
            server_thread.start()
            try:
                result = subprocess.run(
                    [
                        chromium,
                        "--headless",
                        "--no-sandbox",
                        "--disable-gpu",
                        "--disable-dev-shm-usage",
                        "--no-first-run",
                        "--no-default-browser-check",
                        "--window-size=360,900",
                        f"--user-data-dir={profile}",
                        "--dump-dom",
                        f"http://127.0.0.1:{server.server_port}/",
                    ],
                    check=True,
                    capture_output=True,
                    text=True,
                    timeout=30,
                )
            finally:
                server.shutdown()
                server.server_close()
                server_thread.join(timeout=5)

        marker = '<pre id="mock-test-result">'
        if marker not in result.stdout:
            self.fail(
                "Chromium did not finish the browser checks. "
                + result.stdout[-2000:]
                + result.stderr[-1000:]
            )
        result_json = result.stdout.split(marker, 1)[1].split("</pre>", 1)[0]
        self.assertEqual([], __import__("json").loads(result_json).get("failed"))


if __name__ == "__main__":
    unittest.main()
