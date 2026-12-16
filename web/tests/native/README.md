# Native IDE file tests

Run on a standard case-insensitive Windows workspace with Node 24, Python,
MinGW-w64 UCRT and Chromium. These tests start a loopback server in a separate
Playwright output directory per test. They never use the real workspace.
The default Studio suite tests a different frontend.

Run from the repository root in PowerShell. The two tests tagged
`@exclusive` require the server's HELIX-10 exclusive creation change (#19).
Run the full suite on the combined changes before approving them.

```powershell
mingw32-make -B gui
python -m unittest discover -s tests -p "test_gui*.py" -v
Push-Location gui/web
npm ci
npm test
npm run build
Pop-Location
Push-Location web
npm ci
npx playwright install chromium
npx playwright test --config tests/native.config.ts
Pop-Location
```

To use an installed Chrome instead, set `HELIX_CHROME` to the absolute path
of its executable and omit the browser installation command.
