// ONE LAUNCHER FOR EVERY BROWSER PROBE. The probes were written on a Linux VM,
// where `@sparticuz/chromium` unpacks its own binary; on a desktop checkout of
// this repo (Windows) that binary does not exist and every probe died at
// launch, while a real Chrome or Edge sits installed. `launch` resolves the
// right browser for the machine it is on, so the probes run wherever the repo
// lives — and the launch block lives here once instead of thirteen times.
import puppeteer from 'puppeteer-core';
import chromium from '@sparticuz/chromium';
import { existsSync } from 'node:fs';

const DESKTOP_BROWSERS = [
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
  'C:/Program Files (x86)/Google/Chrome/Application/chrome.exe',
  'C:/Program Files/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
];

export async function launch({ args = [], headless = 'shell', ...rest } = {}) {
  let executablePath, base = [];
  if (process.platform === 'win32') {
    executablePath = DESKTOP_BROWSERS.find((p) => existsSync(p));
    if (!executablePath) throw new Error('browser probes on Windows need Chrome or Edge installed');
  } else {
    executablePath = await chromium.executablePath();
    base = chromium.args;
  }
  return puppeteer.launch({
    ...rest,
    headless,
    executablePath,
    args: [...base, '--no-sandbox', '--disable-setuid-sandbox', ...args],
  });
}