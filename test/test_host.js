// Prueba el firmware (compilado para PC) contra el codigo real de esc-configurator.
// Uso: node test/test_host.js <ruta a esc-configurator> <simulador>
const fs = require('fs');
const { spawn } = require('child_process');
const assert = require('assert');
const [repo, sim] = process.argv.slice(2);

const read = (f) => fs.readFileSync(`${repo}/src/utils/${f}`, 'utf8');
class NotEnoughDataError extends Error {}

// Clase Msp completa (solo se sustituyen los imports)
let msp = read('Msp.js').replace(/^import[\s\S]*?;$/gm, '').replace(/^export[\s\S]*$/m, '');
const Msp = new Function('NotEnoughDataError', 'compareVersions', 'store',
  'incrementPacketErrorsByAmount', msp + '\nreturn Msp;')(
  NotEnoughDataError, { compare: () => true }, { dispatch() {} }, () => {});

// Metodos de trama 4way
const fw = read('FourWay.js');
const method = (name) => {
  const m = fw.match(new RegExp(`^  ${name}\\(([^)]*)\\) \\{\\n([\\s\\S]*?)\\n  \\}$`, 'm'));
  assert(m, name);
  return `${name}(${m[1]}) {\n${m[2]}\n}`;
};
const Four = new Function('NotEnoughDataError', 'TooManyParametersError',
  `return class { increasePacketErrors() {}
   ${method('crc16XmodemUpdate')}
   ${method('createMessage')}
   ${method('parseMessage')} };`)(NotEnoughDataError, Error);

const child = spawn(sim, [], { stdio: ['pipe', 'pipe', 'inherit'] });
let waiter = null, acc = Buffer.alloc(0);
child.stdout.on('data', (d) => { acc = Buffer.concat([acc, d]); waiter && waiter(); });

function exchange(out, parse) {
  child.stdin.write(Buffer.from(out));
  return new Promise((resolve, reject) => {
    const t = setTimeout(() => reject(new Error('timeout')), 20000);
    waiter = () => parse(new Uint8Array(acc),
      (v) => { clearTimeout(t); waiter = null; acc = Buffer.alloc(0); resolve(v); },
      (e) => { if (!(e instanceof NotEnoughDataError)) { clearTimeout(t); reject(e); } });
  });
}

const m = new Msp((buf, h) => exchange(buf, h.bind(m)));
const f = new Four();
const cmd = (c, params = [0], addr = 0) =>
  exchange(f.createMessage(c, [...params], addr), f.parseMessage.bind(f));
const ok = async (...a) => { const r = await cmd(...a); assert.strictEqual(r.ack, 0, `ack ${r.ack} cmd ${a[0]}`); return r; };

(async () => {
  assert.strictEqual((await m.getApiVersion()).apiVersion, '1.42.0');
  assert.strictEqual((await m.getFcVariant()).flightControllerIdentifier, 'BTFL');
  await m.getFcVersion(); await m.getBuildInfo(); await m.getBoardInfo(); await m.getUid(); await m.getFeatures();
  assert.strictEqual((await m.getMotorData()).filter((x) => x > 0).length, 4);
  assert((await m.getStatus()).armingDisableFlagsReasons.RX_FAILSAFE);
  await m.getBatteryState();

  {
    assert.strictEqual((await m.set4WayIf()).connectedESCs, 4);
    await ok(0x30);
    for (let esc = 0; esc < 4; esc++) {
      const i = await ok(0x37, [esc]);
      assert.deepStrictEqual([...i.params], [0xB2, 0xE8, 0x63, 1]);
      assert.strictEqual((await ok(0x3A, [16], 0x1A00)).params[0], esc + 1);
      await ok(0x30);
      await ok(0x39, [0x0D]);
      assert((await ok(0x3A, [0], 0x1A00)).params.every((b) => b === 0xFF));
      const data = Array.from({ length: 256 }, (_, k) => (k * 7 + esc) & 0xFF);
      await ok(0x3B, data, 0x1A00);
      await ok(0x3B, [1, 2, 3], 0x1B00);
      assert.deepStrictEqual([...(await ok(0x3A, [0], 0x1A00)).params], data);
      assert.deepStrictEqual([...(await ok(0x3A, [3], 0x1B00)).params], [1, 2, 3]);
      await ok(0x35, [esc]);
    }
    assert.strictEqual((await cmd(0x37, [4])).ack, 8);
    assert.strictEqual((await cmd(0x38)).ack, 2);
    const bad = new Uint8Array(f.createMessage(0x30, [0], 0)); bad[bad.length - 1] ^= 1;
    assert.strictEqual((await exchange(bad, f.parseMessage.bind(f))).ack, 3);
    await ok(0x34); // salir y volver a MSP
    await m.getApiVersion();
  }
  console.log('TODAS LAS PRUEBAS OK');
  child.kill();
})().catch((e) => { console.error(e); child.kill(); process.exit(1); });
