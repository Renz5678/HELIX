import { test as base, expect, type Page } from "@playwright/test";
import { spawn } from "node:child_process";
import { once } from "node:events";
import { cpSync, existsSync, readFileSync } from "node:fs";
import { createServer, type AddressInfo } from "node:net";
import { join, resolve } from "node:path";

const a = "Alpha.helix";
const b = "Beta.helix";
const original = "# saved original\n";
const draft = "# unsaved draft\n";

function workspace(page: Page, root: string) {
  const editor = page.getByLabel("HELIX source editor");
  const tabs = page.getByRole("tablist", { name: "Open modules" });
  const tab = (name: string) => tabs.getByText(name, { exact: true });
  const dirty = tabs.locator('[aria-selected=true]').getByTitle("Unsaved changes");
  const file = (name: string) => page.locator("aside").getByTitle("workspace/rules/" + name, { exact: true });
  const disk = (name: string) => join(root, "workspace", "rules", name);
  const read = (name: string) => readFileSync(disk(name), "utf8");
  const save = page.getByTitle("Save active module (Ctrl+S)");
  const close = (name: string) => page.getByRole("button", { name: "Close " + name, exact: true });
  const answers: (string | boolean)[] = [];
  const errors: string[] = [];
  page.on("pageerror", error => errors.push(error.message));
  page.on("dialog", async dialog => {
    const answer = answers.shift();
    if (answer === undefined) errors.push("Unexpected dialog: " + dialog.message());
    if (answer === false || answer === undefined) await dialog.dismiss();
    else await dialog.accept(typeof answer === "string" ? answer : undefined);
  });

  async function operation(op: string, click: () => Promise<void>, status = 200) {
    const response = page.waitForResponse(r => new URL(r.url()).searchParams.get("op") === op);
    await click();
    expect((await response).status()).toBe(status);
  }

  async function create(name: string, folder = "rules", status = 200) {
    answers.push(name, folder);
    await operation("create", () => page.getByRole("button", { name: "New file" }).click(), status);
    if (status === 200) {
      await expect(file(name)).toBeVisible();
      await expect(tab(name)).toHaveAttribute("aria-selected", "true");
    }
  }

  async function write(text: string) {
    await editor.fill(text);
    await operation("write", () => save.click());
    await expect(dirty).toHaveCount(0);
  }

  async function menu(name: string, action: string) {
    await file(name).click({ button: "right" });
    await page.getByRole("menuitem", { name: action }).click();
  }

  async function remove(name: string) {
    answers.push(true);
    await operation("delete", () => menu(name, "Delete"));
    await expect(file(name)).toHaveCount(0);
  }

  async function rename(from: string, to: string) {
    answers.push(to);
    await operation("rename", () => menu(from, "Rename"));
    await expect(file(to)).toBeVisible();
    await expect(tab(to)).toHaveAttribute("aria-selected", "true");
  }

  return { editor, tab, dirty, file, read, disk, create, write, menu, remove,
    rename, save, close, answers, errors, operation };
}

const test = base.extend<{ ide: ReturnType<typeof workspace> }>({
  ide: async ({ page, request }, use, info) => {
    const root = info.outputPath("sandbox");
    const gui = resolve(import.meta.dirname, "../../../gui");
    cpSync(join(gui, "dist"), join(root, "gui/dist"), { recursive: true });
    const probe = createServer();
    probe.listen(0, "127.0.0.1");
    await once(probe, "listening");
    const { port } = probe.address() as AddressInfo;
    await new Promise<void>(done => probe.close(() => done()));
    const origin = "http://127.0.0.1:" + port;
    const server = spawn(join(gui, "helix-server.exe"), ["--port", String(port), "--no-open"],
      { cwd: root, windowsHide: true, stdio: "ignore" });
    await once(server, "spawn");
    try {
      await expect.poll(async () => {
        const health = await request.get(origin + "/api/health", { timeout: 1000 }).catch(() => null);
        return health?.status();
      }).toBe(200);
      expect(server.exitCode).toBeNull();
      const ide = workspace(page, root);
      await page.route("https://fonts.googleapis.com/**", r => r.fulfill({ contentType: "text/css", body: "" }));
      await page.goto(origin);
      await expect(ide.editor).toBeVisible();
      await use(ide);
      expect(ide.answers).toEqual([]);
      expect(ide.errors).toEqual([]);
    } finally {
      if (server.exitCode === null && server.signalCode === null) {
        const exited = once(server, "exit");
        server.kill();
        await exited;
      }
    }
  },
});

test("duplicate creation preserves bytes and intentional saves survive reload @exclusive", async ({ page, ide }) => {
  await ide.create(a);
  await ide.write(original);
  await ide.create(a, "rules", 409);
  await expect(page.getByText("file already exists", { exact: true })).toBeVisible();
  expect(ide.read(a)).toBe(original);
  await expect(ide.editor).toHaveValue(original);
  await ide.write(draft);
  await page.reload();
  await ide.file(a).click();
  await expect(ide.editor).toHaveValue(draft);
  expect(ide.read(a)).toBe(draft);
});

test("drafts survive switching, opening, samples and cancelled discard", async ({ page, ide }) => {
  await ide.create(a);
  await ide.editor.fill(draft);
  await ide.create(b);
  await ide.tab(a).click();
  await expect(ide.editor).toHaveValue(draft);
  await expect(ide.dirty).toBeVisible();
  await ide.tab(b).click();
  await ide.file(a).click();
  await expect(ide.editor).toHaveValue(draft);
  await page.getByLabel("Load sample rule").selectOption("temporal");
  await expect(ide.tab("sample_temporal.helix")).toBeVisible();
  await ide.tab(a).click();
  ide.answers.push(false);
  await ide.close(a).click();
  await expect(ide.editor).toHaveValue(draft);
  await expect(ide.dirty).toBeVisible();
  ide.answers.push(true);
  await ide.close(a).click();
  await expect(ide.tab(a)).toHaveCount(0);
});

test("rename preserves the stored file and unsaved draft separately", async ({ page, ide }) => {
  const dest = "Beta + 2.helix";
  await ide.create(a);
  await ide.write(original);
  await ide.editor.fill(draft);
  await ide.rename(a, dest);
  expect(ide.read(dest)).toBe(original);
  await expect(ide.editor).toHaveValue(draft);
  await expect(ide.dirty).toBeVisible();
  await ide.write(draft);
  await page.reload();
  await ide.file(dest).click();
  await expect(ide.editor).toHaveValue(draft);
  expect(existsSync(ide.disk(a))).toBe(false);
  await ide.create(a);
  ide.answers.push(dest);
  await ide.menu(a, "Rename");
  await expect(page.getByText("That file is already open. Choose a different name.")).toBeVisible();
  expect(ide.read(dest)).toBe(draft);
  expect(existsSync(ide.disk(a))).toBe(true);
});

test("folder case aliases select one draft and save follows rename", async ({ ide }) => {
  await ide.create(a, "Rules");
  await ide.write(original);
  await ide.editor.fill(draft);
  await ide.tab("sample_basic.helix").click();
  await ide.file(a).click();
  await expect(ide.tab(a)).toHaveAttribute("aria-selected", "true");
  await expect(ide.editor).toHaveValue(draft);
  await ide.rename(a, b);
  await ide.write(draft);
  expect(existsSync(ide.disk(a))).toBe(false);
  expect(ide.read(b)).toBe(draft);
});

test("deleting an edited file retains a draft independent of its replacement", async ({ ide }) => {
  await ide.create(a);
  await ide.editor.fill(draft);
  await ide.remove(a);
  await ide.create(a);
  const fresh = ide.read(a);
  await expect(ide.editor).toHaveValue(fresh);
  await ide.tab("Recovered-" + a).click();
  await expect(ide.editor).toHaveValue(draft);
  await expect(ide.dirty).toBeVisible();
  ide.answers.push(b, "rules");
  await ide.operation("create", () => ide.save.click());
  await expect(ide.file(b)).toBeVisible();
  expect(ide.read(b)).toBe(draft);
  expect(ide.read(a)).toBe(fresh);
});

for (const [label, suffix] of [["period", "."], ["space", " "]]) {
  test("Save As rejects a trailing " + label, async ({ page, ide }) => {
    await ide.create(a);
    await ide.write(original);
    await ide.tab("sample_basic.helix").click();
    await ide.editor.fill(draft);
    ide.answers.push(a + suffix);
    await ide.save.click();
    await expect(page.getByText("A Windows filename cannot end in a space or period.")).toBeVisible();
    await expect(ide.editor).toHaveValue(draft);
    expect(ide.read(a)).toBe(original);
  });
}

test("Save As protects a closed destination @exclusive", async ({ page, ide }) => {
  await ide.create(a);
  await ide.write(original);
  await ide.close(a).click();
  await ide.editor.fill(draft);
  ide.answers.push(a, "rules");
  await ide.operation("create", () => ide.save.click(), 409);
  await expect(page.getByText("file already exists", { exact: true })).toBeVisible();
  await expect(ide.editor).toHaveValue(draft);
  expect(ide.read(a)).toBe(original);
});

test("deleting the last clean tab leaves a usable editor", async ({ ide }) => {
  await ide.create(a);
  await ide.close("sample_basic.helix").click();
  await ide.remove(a);
  await expect(ide.tab(a)).toHaveCount(0);
  await ide.editor.fill(draft);
  await expect(ide.dirty).toBeVisible();
});

test("recreating a deleted file reads new contents", async ({ ide }) => {
  await ide.create(a);
  await ide.write(original);
  await ide.remove(a);
  await ide.create(a);
  expect(ide.read(a)).not.toBe(original);
  await expect(ide.editor).toHaveValue(ide.read(a));
  await expect(ide.dirty).toHaveCount(0);
});
