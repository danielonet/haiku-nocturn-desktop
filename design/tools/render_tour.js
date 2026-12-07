// Render design/showcase/tour.html into an MP4 movie and a poster image.
//
//   node design/tools/render_tour.js [out.mp4]
//
// Needs Node with Playwright (npm install playwright, then npx playwright install
// chromium) and ffmpeg on the PATH. The tour is drawn frame by frame at 1920x1080
// and 30 frames a second: each frame calls window.renderAt(seconds) in the page,
// takes a screenshot and pipes it into ffmpeg, so no frames are written to disk.
// The default output is design/showcase/nocturne-tour.mp4, with poster.jpg beside it.
// CRF 26 keeps the movie near 12 MB with small text still sharp.

const path = require("path");
const { spawn } = require("child_process");
const { chromium } = require("playwright");

const FPS = 30;
const showcase = path.resolve(__dirname, "..", "showcase");
const out = path.resolve(process.argv[2] || path.join(showcase, "nocturne-tour.mp4"));
const poster = path.join(path.dirname(out), "poster.jpg");
const POSTER_AT = 6.0;    // seconds into the tour: the desktop scene

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1920, height: 1080 } });
  const errors = [];
  page.on("pageerror", e => errors.push(e.message));
  await page.goto("file://" + path.join(showcase, "tour.html") + "?render", { waitUntil: "load" });
  await page.waitForFunction(() => window.tourReady === true, null, { timeout: 120000 });
  await page.waitForTimeout(1500);   // let photos and fonts settle in every frame
  const length = await page.evaluate(() => window.TOUR_LENGTH);
  const frames = Math.round(length * FPS);

  await page.evaluate(t => window.renderAt(t), POSTER_AT);
  await page.screenshot({ path: poster, type: "jpeg", quality: 90 });

  const ffmpeg = spawn("ffmpeg", ["-y", "-loglevel", "error", "-f", "image2pipe", "-framerate", String(FPS),
    "-c:v", "mjpeg", "-i", "-", "-c:v", "libx264", "-preset", "slow", "-crf", "26", "-pix_fmt", "yuv420p",
    "-movflags", "+faststart", out], { stdio: ["pipe", "inherit", "inherit"] });
  const done = new Promise((resolve, reject) =>
    ffmpeg.on("close", code => code === 0 ? resolve() : reject(new Error("ffmpeg exited with " + code))));

  for (let i = 0; i < frames; i++) {
    await page.evaluate(t => window.renderAt(t), i / FPS);
    const shot = await page.screenshot({ type: "jpeg", quality: 92 });
    if (!ffmpeg.stdin.write(shot)) await new Promise(r => ffmpeg.stdin.once("drain", r));
    if (i % (FPS * 10) === 0) console.log(`frame ${i} of ${frames}`);
  }
  ffmpeg.stdin.end();
  await done;
  await browser.close();
  if (errors.length) console.log("page errors:", errors);
  console.log(`wrote ${out} (${(length).toFixed(1)} s) and ${poster}`);
})().catch(e => { console.error(e); process.exit(1); });
