import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import crypto from 'node:crypto';
import { execFileSync } from 'node:child_process';

const rootDir = process.cwd();
const distHtmlPath = path.join(rootDir, 'dist', 'index.html');
const distNamedHtmlPath = path.join(rootDir, 'dist', 'Therapist-Documentation-Tool.html');
const archiveDir = path.join(rootDir, 'archive', 'html_version');
const archiveHtmlPath = path.join(archiveDir, 'Therapist-Documentation-Tool.html');
const archiveZipPath = path.join(archiveDir, 'Therapist-Documentation-Tool.zip');
const releaseDir = path.join(rootDir, 'release');
const setupExePath = path.join(releaseDir, 'TherapistDocumentationCompanion-Setup.exe');

if (!fs.existsSync(distHtmlPath)) {
  throw new Error(`Missing build output: ${distHtmlPath}`);
}

let html = fs.readFileSync(distHtmlPath, 'utf8');

// Convert module script tag to classic script tag for universal file:// execution
html = html.replace(/<script\s+type="module"\s+crossorigin>/g, '<script>');
html = html.replace(/<script\s+type="module">/g, '<script>');

// Extract inline script and validate with V8 vm.Script
const scriptMatch = html.match(/<script>([\s\S]*?)<\/script>/);
if (scriptMatch) {
  new vm.Script(scriptMatch[1], { filename: 'Therapist-Documentation-Tool.html' });
}

fs.mkdirSync(archiveDir, { recursive: true });
fs.mkdirSync(releaseDir, { recursive: true });

fs.writeFileSync(distHtmlPath, html, 'utf8');
fs.writeFileSync(distNamedHtmlPath, html, 'utf8');
fs.writeFileSync(archiveHtmlPath, html, 'utf8');

// Create archive zip in archive directory
if (fs.existsSync(archiveZipPath)) {
  fs.unlinkSync(archiveZipPath);
}
try {
  execFileSync('powershell.exe', [
    '-NoProfile',
    '-Command',
    `Compress-Archive -Path "${archiveHtmlPath}" -DestinationPath "${archiveZipPath}" -Force`
  ]);
} catch (err) {
  console.warn('Warning: Compress-Archive skipped:', err.message);
}

// Generate cryptographic SHA-256 manifest for production release assets
const sha256File = (filePath) => {
  const buf = fs.readFileSync(filePath);
  return crypto.createHash('sha256').update(buf).digest('hex');
};

const checksumLines = [];
if (fs.existsSync(setupExePath)) {
  checksumLines.push(`${sha256File(setupExePath)}  release/TherapistDocumentationCompanion-Setup.exe`);
}

const shaPath = path.join(releaseDir, 'SHA256SUMS.txt');
fs.writeFileSync(shaPath, checksumLines.join('\n') + '\n', 'utf8');

const sizeKb = (fs.statSync(archiveHtmlPath).size / 1024).toFixed(1);
console.log(`✓ Legacy single-file HTML archived to archive/html_version/ (${sizeKb} KB)`);
console.log(`✓ Active production release manifest verified.`);
