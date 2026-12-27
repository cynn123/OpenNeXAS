#!/usr/bin/env node
// Streaming ZIP32 APK Asset Injector + APK Signature Scheme v2 Signer.
// Cleanly copies all non-signature entries from shell.apk with exact Android alignment
// (16384-byte alignment for stored .so libs for Android 15+, 4-byte alignment for all other stored files
// including resources.arsc), appends game assets as STORE under assets/game/, writes assets/game/manifest.txt,
// and signs with APK Signature Scheme v2 (RSA-2048 + SHA-256).

import fs from 'fs';
import crypto from 'crypto';

// Fast IEEE 802.3 CRC-32 table
const CRC_TABLE = new Uint32Array(256);
for (let i = 0; i < 256; i++) {
  let c = i;
  for (let k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) : (c >>> 1);
  CRC_TABLE[i] = c >>> 0;
}
function crc32Update(crc, buf, len) {
  let c = crc ^ 0xFFFFFFFF;
  for (let i = 0; i < len; i++) c = CRC_TABLE[(c ^ buf[i]) & 0xFF] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}

function lp(buf) {
  const out = Buffer.allocUnsafe(4 + buf.length);
  out.writeUInt32LE(buf.length, 0);
  buf.copy(out, 4);
  return out;
}
function u32le(v) {
  const b = Buffer.allocUnsafe(4);
  b.writeUInt32LE(v >>> 0, 0);
  return b;
}

function parseShellEntries(shellBuf) {
  let eocdOff = shellBuf.length - 22;
  const minOff = Math.max(0, shellBuf.length - 65557);
  while (eocdOff >= minOff && shellBuf.readUInt32LE(eocdOff) !== 0x06054B50) eocdOff--;
  if (eocdOff < minOff) throw new Error('Invalid shell APK: EOCD not found');

  const cdCount = shellBuf.readUInt16LE(eocdOff + 10);
  const cdOff = shellBuf.readUInt32LE(eocdOff + 16);

  const entries = [];
  let p = cdOff;
  for (let i = 0; i < cdCount; i++) {
    if (shellBuf.readUInt32LE(p) !== 0x02014B50) throw new Error('Corrupt CD entry at ' + p);
    const flags = shellBuf.readUInt16LE(p + 8);
    const method = shellBuf.readUInt16LE(p + 10);
    const crc = shellBuf.readUInt32LE(p + 16);
    const compSize = shellBuf.readUInt32LE(p + 20);
    const uncompSize = shellBuf.readUInt32LE(p + 24);
    const nameLen = shellBuf.readUInt16LE(p + 28);
    const extraLen = shellBuf.readUInt16LE(p + 30);
    const commentLen = shellBuf.readUInt16LE(p + 32);
    const lfhOff = shellBuf.readUInt32LE(p + 42);
    const entryLen = 46 + nameLen + extraLen + commentLen;
    const name = shellBuf.subarray(p + 46, p + 46 + nameLen).toString('utf8');

    const isOldV1Sig = name.startsWith('META-INF/') && (
      name === 'META-INF/MANIFEST.MF' ||
      name.endsWith('.SF') || name.endsWith('.RSA') || name.endsWith('.DSA') || name.endsWith('.EC')
    );

    if (!isOldV1Sig) {
      if (shellBuf.readUInt32LE(lfhOff) !== 0x04034B50) throw new Error('Corrupt LFH for ' + name);
      const lfhNameLen = shellBuf.readUInt16LE(lfhOff + 26);
      const lfhExtraLen = shellBuf.readUInt16LE(lfhOff + 28);
      const dataStart = lfhOff + 30 + lfhNameLen + lfhExtraLen;
      entries.push({
        name,
        method,
        flags: flags & ~0x0008, // clear data descriptor bit since we write exact crc/sizes in LFH
        crc,
        compSize,
        uncompSize,
        cdTemplate: Buffer.from(shellBuf.subarray(p, p + entryLen)),
        lfhHeader30: Buffer.from(shellBuf.subarray(lfhOff, lfhOff + 30)),
        nameBytes: shellBuf.subarray(lfhOff + 30, lfhOff + 30 + lfhNameLen),
        payload: shellBuf.subarray(dataStart, dataStart + compSize),
      });
    }
    p += entryLen;
  }
  return entries;
}

function makeStoredLfhAndCd(zipName, size, crc32, lfhOffset, padLen) {
  const nameBuf = Buffer.from(zipName, 'utf8');
  const extraBuf = padLen > 0 ? Buffer.alloc(padLen, 0) : Buffer.alloc(0);

  const lfh = Buffer.alloc(30 + nameBuf.length + extraBuf.length);
  lfh.writeUInt32LE(0x04034B50, 0);
  lfh.writeUInt16LE(20, 4);
  lfh.writeUInt16LE(0x0800, 6);
  lfh.writeUInt16LE(0, 8);
  lfh.writeUInt16LE(0, 10);
  lfh.writeUInt16LE(0x5821, 12);
  lfh.writeUInt32LE(crc32 >>> 0, 14);
  lfh.writeUInt32LE(size >>> 0, 18);
  lfh.writeUInt32LE(size >>> 0, 22);
  lfh.writeUInt16LE(nameBuf.length, 26);
  lfh.writeUInt16LE(extraBuf.length, 28);
  nameBuf.copy(lfh, 30);
  extraBuf.copy(lfh, 30 + nameBuf.length);

  const cd = Buffer.alloc(46 + nameBuf.length);
  cd.writeUInt32LE(0x02014B50, 0);
  cd.writeUInt16LE(20, 4);
  cd.writeUInt16LE(20, 6);
  cd.writeUInt16LE(0x0800, 8);
  cd.writeUInt16LE(0, 10);
  cd.writeUInt16LE(0, 12);
  cd.writeUInt16LE(0x5821, 14);
  cd.writeUInt32LE(crc32 >>> 0, 16);
  cd.writeUInt32LE(size >>> 0, 20);
  cd.writeUInt32LE(size >>> 0, 24);
  cd.writeUInt16LE(nameBuf.length, 28);
  cd.writeUInt16LE(0, 30);
  cd.writeUInt16LE(0, 32);
  cd.writeUInt16LE(0, 34);
  cd.writeUInt16LE(0, 36);
  cd.writeUInt32LE(0, 38);
  cd.writeUInt32LE(lfhOffset >>> 0, 42);
  nameBuf.copy(cd, 46);

  return { lfh, cd };
}

function makeEocd(entryCount, cdSize, cdOffset) {
  const eocd = Buffer.alloc(22);
  eocd.writeUInt32LE(0x06054B50, 0);
  eocd.writeUInt16LE(0, 4);
  eocd.writeUInt16LE(0, 6);
  eocd.writeUInt16LE(entryCount, 8);
  eocd.writeUInt16LE(entryCount, 10);
  eocd.writeUInt32LE(cdSize >>> 0, 12);
  eocd.writeUInt32LE(cdOffset >>> 0, 16);
  eocd.writeUInt16LE(0, 20);
  return eocd;
}

function hashChunksFromFile(fd, start, length, chunkDigests) {
  const CHUNK = 1024 * 1024;
  const buf = Buffer.allocUnsafe(CHUNK);
  const hdr = Buffer.allocUnsafe(5);
  hdr[0] = 0xA5;
  let remaining = length;
  let pos = start;
  while (remaining > 0) {
    const take = Math.min(CHUNK, remaining);
    let readTotal = 0;
    while (readTotal < take) {
      const n = fs.readSync(fd, buf, readTotal, take - readTotal, pos + readTotal);
      if (n <= 0) throw new Error('Unexpected EOF while hashing section 1');
      readTotal += n;
    }
    hdr.writeUInt32LE(take, 1);
    const h = crypto.createHash('sha256');
    h.update(hdr);
    h.update(buf.subarray(0, take));
    chunkDigests.push(h.digest());
    pos += take;
    remaining -= take;
  }
}

function hashChunksFromBuffer(buf, chunkDigests) {
  const CHUNK = 1024 * 1024;
  const hdr = Buffer.allocUnsafe(5);
  hdr[0] = 0xA5;
  for (let off = 0; off < buf.length; off += CHUNK) {
    const slice = buf.subarray(off, Math.min(buf.length, off + CHUNK));
    hdr.writeUInt32LE(slice.length, 1);
    const h = crypto.createHash('sha256');
    h.update(hdr);
    h.update(slice);
    chunkDigests.push(h.digest());
  }
}

function buildApkSigningBlockV2(topDigest, keyPem, certDer) {
  const ALGO_RSA_PKCS1_V1_5_SHA256 = 0x0103;
  const digestEntry = lp(Buffer.concat([u32le(ALGO_RSA_PKCS1_V1_5_SHA256), lp(topDigest)]));
  const digests = lp(digestEntry);
  const certificates = lp(lp(certDer));
  const additionalAttrs = lp(Buffer.alloc(0));
  const signedDataInner = Buffer.concat([digests, certificates, additionalAttrs]);

  const signer = crypto.createSign('RSA-SHA256');
  signer.update(signedDataInner);
  const sigBytes = signer.sign(keyPem);

  const sigEntry = lp(Buffer.concat([u32le(ALGO_RSA_PKCS1_V1_5_SHA256), lp(sigBytes)]));
  const signatures = lp(sigEntry);

  const x509 = new crypto.X509Certificate(certDer);
  const pubKeyDer = x509.publicKey.export({ type: 'spki', format: 'der' });

  const signerBlock = lp(Buffer.concat([lp(signedDataInner), signatures, lp(pubKeyDer)]));
  const v2Block = lp(signerBlock);

  const pairLen = 4 + v2Block.length;
  const pair = Buffer.allocUnsafe(8 + pairLen);
  pair.writeBigUInt64LE(BigInt(pairLen), 0);
  pair.writeUInt32LE(0x7109871A, 8);
  v2Block.copy(pair, 12);

  // Align APK Signing Block size to 4096-byte multiple with Verity padding block (0x42726577)
  let padPair = Buffer.alloc(0);
  const rawTotal = 8 + pair.length + 24;
  const rem = rawTotal % 4096;
  if (rem !== 0) {
    let needed = 4096 - rem;
    if (needed < 12) needed += 4096;
    const padDataLen = needed - 12;
    padPair = Buffer.alloc(needed, 0);
    padPair.writeBigUInt64LE(BigInt(4 + padDataLen), 0);
    padPair.writeUInt32LE(0x42726577, 8);
  }

  const sizeExclFirst8 = BigInt(pair.length + padPair.length + 24);
  const magic = Buffer.from('APK Sig Block 42', 'ascii');
  const out = Buffer.allocUnsafe(8 + pair.length + padPair.length + 24);
  out.writeBigUInt64LE(sizeExclFirst8, 0);
  pair.copy(out, 8);
  padPair.copy(out, 8 + pair.length);
  out.writeBigUInt64LE(sizeExclFirst8, 8 + pair.length + padPair.length);
  magic.copy(out, 8 + pair.length + padPair.length + 8);
  return out;
}

function parseArgs(argv) {
  const args = {};
  for (let i = 2; i < argv.length; i++) {
    if (argv[i].startsWith('--')) {
      const k = argv[i].slice(2);
      if (i + 1 < argv.length && !argv[i + 1].startsWith('--')) args[k] = argv[++i];
      else args[k] = true;
    }
  }
  return args;
}

function main() {
  const args = parseArgs(process.argv);
  if (!args.shell || !args.out || !args.key || !args.cert) {
    console.error('Usage: node pack_apk_v2.mjs --shell <shell.apk> --out <out.apk> --key <key.pem> --cert <cert.der> [--manifest-json <files.json>] [--test-only]');
    process.exit(1);
  }

  const shellBuf = fs.readFileSync(args.shell);
  const keyPem = fs.readFileSync(args.key, 'utf8');
  const certDer = fs.readFileSync(args.cert);

  console.log('Parsing shell APK:', args.shell, '(' + shellBuf.length + ' bytes)');
  const shellEntries = parseShellEntries(shellBuf);
  console.log('Kept shell entries:', shellEntries.length);

  const items = args['test-only']
    ? []
    : JSON.parse(fs.readFileSync(args['manifest-json'], 'utf8'));

  const manifestLines = items.map(it => `${it.rel}|${fs.statSync(it.src).size}`);
  const manifestBuf = Buffer.from(manifestLines.join('\n') + '\n', 'utf8');

  const outFd = fs.openSync(args.out, 'w+');
  let offset = 0;
  const allCdEntries = [];

  // 1. Write all shell entries with clean Android alignment (16384B for stored .so, 4B for other stored files)
  for (const e of shellEntries) {
    const align = (e.method === 0) ? (e.name.endsWith('.so') ? 16384 : 4) : 1;
    const baseDataStart = offset + 30 + e.nameBytes.length;
    const padLen = align > 1 ? ((align - (baseDataStart % align)) % align) : 0;

    const lfh = Buffer.alloc(30 + e.nameBytes.length + padLen);
    e.lfhHeader30.copy(lfh, 0);
    lfh.writeUInt16LE(e.flags, 6);
    lfh.writeUInt32LE(e.crc >>> 0, 14);
    lfh.writeUInt32LE(e.compSize >>> 0, 18);
    lfh.writeUInt32LE(e.uncompSize >>> 0, 22);
    lfh.writeUInt16LE(e.nameBytes.length, 26);
    lfh.writeUInt16LE(padLen, 28);
    e.nameBytes.copy(lfh, 30);

    const cd = Buffer.from(e.cdTemplate);
    cd.writeUInt16LE(e.flags, 8);
    cd.writeUInt32LE(offset >>> 0, 42);

    fs.writeSync(outFd, lfh, 0, lfh.length, offset);
    offset += lfh.length;
    if (e.payload.length > 0) {
      fs.writeSync(outFd, e.payload, 0, e.payload.length, offset);
      offset += e.payload.length;
    }
    allCdEntries.push(cd);
  }

  // 2. Append assets/game/manifest.txt and all bundled game files (STORE, 4-byte aligned)
  const ioBuf = Buffer.allocUnsafe(4 * 1024 * 1024);

  function appendBufferEntry(zipName, dataBuf) {
    const nameLen = Buffer.byteLength(zipName, 'utf8');
    const padLen = (4 - ((offset + 30 + nameLen) % 4)) % 4;
    const crc = crc32Update(0, dataBuf, dataBuf.length);
    const { lfh, cd } = makeStoredLfhAndCd(zipName, dataBuf.length, crc, offset, padLen);
    fs.writeSync(outFd, lfh, 0, lfh.length, offset);
    offset += lfh.length;
    fs.writeSync(outFd, dataBuf, 0, dataBuf.length, offset);
    offset += dataBuf.length;
    allCdEntries.push(cd);
  }

  function appendFileEntry(zipName, srcPath) {
    const fileSize = fs.statSync(srcPath).size;
    const nameLen = Buffer.byteLength(zipName, 'utf8');
    const padLen = (4 - ((offset + 30 + nameLen) % 4)) % 4;
    const lfhOffset = offset;
    const lfhLen = 30 + nameLen + padLen;
    offset += lfhLen;

    const inFd = fs.openSync(srcPath, 'r');
    let crc = 0;
    let copied = 0;
    while (copied < fileSize) {
      const n = fs.readSync(inFd, ioBuf, 0, Math.min(ioBuf.length, fileSize - copied), copied);
      if (n <= 0) break;
      crc = crc32Update(crc, ioBuf, n);
      fs.writeSync(outFd, ioBuf, 0, n, offset);
      offset += n;
      copied += n;
    }
    fs.closeSync(inFd);
    if (copied !== fileSize) throw new Error('Short read on ' + srcPath);

    const { lfh, cd } = makeStoredLfhAndCd(zipName, fileSize, crc, lfhOffset, padLen);
    fs.writeSync(outFd, lfh, 0, lfh.length, lfhOffset);
    allCdEntries.push(cd);
    console.log(`  + ${zipName} (${(fileSize / 1048576).toFixed(2)} MiB, crc=${crc.toString(16).padStart(8, '0')})`);
  }

  appendBufferEntry('assets/game/manifest.txt', manifestBuf);
  for (const it of items) {
    appendFileEntry('assets/game/' + it.rel, it.src);
  }

  const section1End = offset;
  const allCdBuf = Buffer.concat(allCdEntries);
  const totalEntryCount = allCdEntries.length;
  const eocdPre = makeEocd(totalEntryCount, allCdBuf.length, section1End);

  console.log('Computing APK Signature Scheme v2 digest over', (section1End / 1048576).toFixed(2), 'MiB...');
  const chunkDigests = [];
  hashChunksFromFile(outFd, 0, section1End, chunkDigests);
  hashChunksFromBuffer(allCdBuf, chunkDigests);
  hashChunksFromBuffer(eocdPre, chunkDigests);

  const topHdr = Buffer.allocUnsafe(5);
  topHdr[0] = 0x5A;
  topHdr.writeUInt32LE(chunkDigests.length, 1);
  const topHash = crypto.createHash('sha256');
  topHash.update(topHdr);
  for (const d of chunkDigests) topHash.update(d);
  const topDigest = topHash.digest();

  const sigBlock = buildApkSigningBlockV2(topDigest, keyPem, certDer);
  const finalCdOff = section1End + sigBlock.length;
  const eocdFinal = makeEocd(totalEntryCount, allCdBuf.length, finalCdOff);

  const totalFinalSize = finalCdOff + allCdBuf.length + eocdFinal.length;
  if (totalFinalSize > 0xFFFFFFFF) {
    fs.closeSync(outFd);
    throw new Error(`APK exceeds 4 GiB ZIP32 limit: ${totalFinalSize} bytes`);
  }

  fs.writeSync(outFd, sigBlock, 0, sigBlock.length, section1End);
  fs.writeSync(outFd, allCdBuf, 0, allCdBuf.length, finalCdOff);
  fs.writeSync(outFd, eocdFinal, 0, eocdFinal.length, finalCdOff + allCdBuf.length);
  fs.closeSync(outFd);

  console.log(`Done! Output APK: ${args.out}`);
  console.log(`Final size: ${totalFinalSize} bytes (${(totalFinalSize / 1048576).toFixed(2)} MiB / ${(totalFinalSize / 1073741824).toFixed(3)} GiB)`);
  console.log(`Under 2.00 GiB safe limit: ${totalFinalSize < 2147483647}`);
}

main();
