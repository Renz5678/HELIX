import { defineConfig } from "@playwright/test";

// The native Windows IDE is served by gui/helix-server, not the Studio dev server.
export default defineConfig({
  testDir: "./native",
  workers: 1,
  timeout: 45000,
  use: {
    viewport: { width: 1550, height: 950 },
    launchOptions: process.env.HELIX_CHROME ? { executablePath: process.env.HELIX_CHROME } : {},
    screenshot: "only-on-failure",
  },
});
