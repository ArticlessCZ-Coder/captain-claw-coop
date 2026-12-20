import {unstable_dev} from "wrangler";
import assert from "node:assert/strict";
import {randomBytes} from "node:crypto";
const worker = await unstable_dev("worker.mjs", {
  local:true, ip:"127.0.0.1", port:0, persist:false, vars:{TEST_EXPIRY:"yes"}, experimental:{disableExperimentalWarning:true}
});
try {
  const url = "http://127.0.0.1:" + worker.port;
  const code = "K7M49X2P", token = () => randomBytes(32).toString("hex");
  const host = token(), guests = [token(),token()];
  const request = (op, who, version=1) => fetch(url+"/"+op, {method:"POST",
    body:JSON.stringify({code,token:who,version,sdp:"v=0"})});
  assert.equal((await request("create",host,2)).status,426);
  assert.equal((await request("create",host)).status,200);
  const claims = await Promise.all(guests.map(g=>request("join",g)));
  assert.deepEqual(claims.map(r=>r.status).sort(),[200,409]);
  assert.equal((await request("poll",guests[0])).status,403);
  const guest = guests[claims.findIndex(r=>r.ok)];
  assert.equal((await request("answer",guest)).status,200);
  assert.equal((await (await request("poll",host)).json()).sdp,"v=0");
  assert.equal((await request("close",host)).status,200);
  assert.equal((await request("join",guest)).status,404);
  assert.equal((await request("create",host)).status,200);
  await new Promise(resolve=>setTimeout(resolve,1800));
  assert.equal((await request("join",guest)).status,404);
  console.log("PASS room, version, exclusive claim, answer, teardown, expiry");
  if (process.argv.includes("--bridge")) {
    const {execFile} = await import("node:child_process");
    const {promisify} = await import("node:util");
    const r = await promisify(execFile)("go",["test","-count=1","-v","."],
      {cwd:"bridge",env:{...process.env,CLAW_TEST_URL:url}});
    console.log(r.stdout);
    const relay = await promisify(execFile)("go",["test","-count=1","-v","."],
      {cwd:"bridge",env:{...process.env,CLAW_TEST_URL:url,CLAW_FORCE_RELAY:"1"}});
    console.log("Forced fallback",relay.stdout);
  }
} finally { await worker.stop(); }
