// Optional end-to-end UI checks. Start scripts/run_dashboard.py first; NEVER target a device.
import assert from "node:assert/strict";
import { mkdir, readFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { chromium } from "playwright-core";
import Chromium from "@sparticuz/chromium";

const base = process.env.AGRIDRY_DEMO_URL || "http://127.0.0.1:8080";
const output = fileURLToPath(
  new URL("../../.cache/screenshots/", import.meta.url),
);
await mkdir(output, { recursive: true });
// Wait for the virtual server to compile/start (especially on CI), then refuse any device.
let initialStatus;
for (let attempt = 0; attempt < 40; attempt++) {
  try {
    const response = await fetch(`${base}/api/status`, {
      signal: AbortSignal.timeout(1000),
    });
    if (response.ok) {
      initialStatus = await response.json();
      break;
    }
  } catch {
    /* Server may still be compiling the native core. */
  }
  await new Promise((resolve) => setTimeout(resolve, 250));
}
assert.equal(
  initialStatus?.profile,
  "desktop_demo",
  "Run against a fresh desktop simulator only.",
);
const browser = await chromium.launch({
  executablePath:
    process.env.CHROMIUM_EXECUTABLE || (await Chromium.executablePath()),
  args: Chromium.args.filter(
    (flag) =>
      ![
        "--disable-web-security",
        "--disable-site-isolation-trials",
        "--allow-running-insecure-content",
      ].includes(flag),
  ),
  headless: true,
});
const page = await browser.newPage({
  viewport: { width: 1440, height: 1080 },
  deviceScaleFactor: 1,
});
const errors = [],
  external = [];
page.on("pageerror", (error) => errors.push(error.message));
page.on("request", (request) => {
  if (new URL(request.url()).origin !== new URL(base).origin)
    external.push(request.url());
});
page.on("dialog", (dialog) => dialog.accept());
const state = async (expected) =>
  page.waitForFunction(
    (value) => document.body.dataset.phase === value,
    expected,
  );
const action = async (id, expected) => {
  await page.locator(`#${id}`).click();
  await state(expected);
};
const scenario = async (name, expected) => {
  await page.locator(`[data-demo="${name}"]`).click();
  await state(expected);
};
try {
  await page.goto(base, { waitUntil: "networkidle" });
  await page.waitForFunction(
    () => document.body.dataset.profile === "desktop_demo",
  );
  assert.equal((await page.request.get(`${base}/api/status`)).status(), 200);
  assert.equal(
    await page.locator("#start").isDisabled(),
    true,
    "read-only before token",
  );
  await page.locator("#demoConnect").click();
  await page.waitForFunction(() => !document.getElementById("start").disabled);
  await state("setup");
  // A clean, real browser-rendered overview. The README caption identifies synthetic data.
  await page.locator("#controlToken").fill("");
  await page.evaluate(() => document.activeElement?.blur());
  await page.locator("#toast").waitFor({ state: "hidden" });
  await page.evaluate(() => window.scrollTo(0, 0));
  await page.screenshot({
    path: `${output}/dashboard-overview.png`,
    fullPage: false,
  });
  await page.screenshot({
    path: `${output}/dashboard-desktop.png`,
    fullPage: true,
  });
  await page.locator("#demoConnect").click();
  await page.waitForFunction(() => !document.getElementById("start").disabled);
  await page.locator("#initialMoisture").fill("55");
  await page.locator("#finalMoisture").fill("11");
  await page.locator("#setpoint").fill("40");
  await page.locator("#saveRecipe").click();
  await page.waitForFunction(() => !document.getElementById("start").disabled);
  await action("start", "drying");
  assert.equal(
    (await (await page.request.get(`${base}/api/status`)).json()).actuators
      .heater_applied_pct,
    0,
  );
  await action("pause", "paused");
  await action("resume", "drying");
  await scenario("door_open", "paused");
  assert.equal(await page.locator("#resume").isDisabled(), true);
  await scenario("restore", "paused");
  await page.waitForFunction(() => !document.getElementById("resume").disabled);
  await action("resume", "drying");
  await scenario("overheat", "fault");
  assert.equal(await page.locator("#faultBanner").isVisible(), true);
  assert.equal(await page.locator("#reset_fault").isDisabled(), true);
  await scenario("restore", "fault");
  await page.waitForFunction(
    () => !document.getElementById("reset_fault").disabled,
  );
  await action("reset_fault", "paused");
  await action("resume", "drying");
  await scenario("sensor_loss", "fault");
  await scenario("restore", "fault");
  await page.waitForFunction(
    () => !document.getElementById("reset_fault").disabled,
  );
  await action("reset_fault", "paused");
  await action("resume", "drying");
  await scenario("advance", "target_reached");
  await page.locator("#continueMoisture").fill("10");
  await page.locator("#continueButton").click();
  await state("drying");
  await scenario("advance", "target_reached");
  await action("finish", "finished");
  const csv = await (await page.request.get(`${base}/api/log.csv`)).text();
  assert.ok(
    csv.includes("estimated_moisture_pct") && csv.split("\n").length > 3,
  );
  await action("new_batch", "setup");
  await page.locator("#controlToken").fill("");
  await page.evaluate(() => document.activeElement?.blur());
  await page.locator("#toast").waitFor({ state: "hidden" });
  // Load the actual flash bundle too: catch lost CSS/script inlining after HTML edits.
  const header = await readFile(
    new URL("../../src/agridry/full/dashboard.h", import.meta.url),
    "utf8",
  );
  const marker = 'R"AGRIDRY_UI(';
  const bundledHtml = header.slice(
    header.indexOf(marker) + marker.length,
    header.lastIndexOf(')AGRIDRY_UI"'),
  );
  await page.route("**/__embedded", (route) =>
    route.fulfill({ body: bundledHtml, contentType: "text/html" }),
  );
  await page.goto(`${base}/__embedded`, { waitUntil: "networkidle" });
  await page.waitForFunction(
    () => document.body.dataset.profile === "desktop_demo",
  );
  assert.equal(
    await page
      .locator(".sidebar")
      .evaluate((el) => getComputedStyle(el).position),
    "fixed",
    "flash CSS is inlined",
  );
  for (const width of [768, 390, 320]) {
    await page.setViewportSize({ width, height: 844 });
    await page.evaluate(() => window.scrollTo(0, 0));
    await page.waitForFunction(
      () => document.documentElement.scrollWidth <= innerWidth,
    );
    if (width === 390)
      await page.screenshot({
        path: `${output}/dashboard-mobile.png`,
        fullPage: true,
      });
  }
  await page.setViewportSize({ width: 1440, height: 1080 });
  await page.route("**/api/status", (route) => route.abort());
  await page.waitForFunction(
    () => !document.getElementById("offlineBanner").hidden,
    null,
    { timeout: 10000 },
  );
  assert.equal(
    await page.locator("#start").isDisabled(),
    true,
    "offline commands disabled",
  );
  assert.deepEqual(errors, [], "no uncaught JavaScript errors");
  assert.deepEqual(external, [], "no remote assets or services");
  console.log(
    "PASS desktop + 768/390/320px layouts; token gating; recipe; start/pause/resume; door; overheat; sensor fault; reset; target/continue/finish/new; CSV; offline controls; no external requests.",
  );
} finally {
  await browser.close();
}
