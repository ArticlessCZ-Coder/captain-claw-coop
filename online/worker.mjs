// Signalling only. WebRTC packets never pass through the room service.
import { DurableObject } from "cloudflare:workers";

const lifetime = 180000;
const reply = (status, data = {}) => Response.json(data, {
  status, headers: { "Cache-Control": "no-store" }
});

export default {
  async fetch(request, env) {
    if (request.method !== "POST") return reply(405);
    const op = new URL(request.url).pathname;
    if (!["/create", "/join", "/answer", "/poll", "/close", "/ice"].includes(op)) return reply(404);
    const length = Number(request.headers.get("content-length"));
    if (!length || length > 32768) return reply(413);
    const key = request.headers.get("CF-Connecting-IP") || "local";
    const limiter = op === "/poll" ? env.POLLS : env.ATTEMPTS;
    if (!(await limiter.limit({key})).success) return reply(429);
    const data = await request.json().catch(() => null);
    if (data?.version !== 1) return reply(426);
    if (op === "/ice") {
      const servers = [{urls:["stun:stun.cloudflare.com:3478"]}];
      // Only a private operator deployment may opt in to metered relay use.
      if (env.ENABLE_TURN === "yes" && env.TURN_ID && env.TURN_TOKEN) {
        const res = await fetch("https://rtc.live.cloudflare.com/v1/turn/keys/" +
          env.TURN_ID + "/credentials/generate", {
          method: "POST", headers: { Authorization: "Bearer " + env.TURN_TOKEN,
            "Content-Type": "application/json" }, body: JSON.stringify({ttl: 7200})
        });
        if (!res.ok) return reply(503);
        const {iceServers} = await res.json();
        return reply(200,{servers:[iceServers].flat()});
      }
      return reply(200,{servers});
    }
    if (typeof data.code !== "string" || !/^[A-HJ-NP-Z2-9]{8}$/.test(data.code) ||
        typeof data.token !== "string" || !/^[a-f0-9]{64}$/.test(data.token)) return reply(400);
    const room = env.ROOMS.get(env.ROOMS.idFromName(data.code));
    return room.exchange(op, data.token, data.sdp);
  }
};

// Serialize every claim, including the storage read, across concurrent requests.
export class Room extends DurableObject {
  async exchange(op, token, sdp) {
    return this.ctx.blockConcurrencyWhile(async () => {
      const store = this.ctx.storage;
      const r = await store.get("room");
      const live = r && r.expires > Date.now();
      if (op === "/create" || op === "/answer") {
        if (typeof sdp !== "string" || !sdp.startsWith("v=0") || sdp.length > 24000)
          return reply(400);
      }
      if (op === "/create") {
        if (live) return reply(409);
        const expires = Date.now() + (this.env.TEST_EXPIRY === "yes" ? 1500 : lifetime);
        await store.setAlarm(expires);
        await store.put("room", {host:token, offer:sdp, expires});
        return reply(200);
      }
      if (!live) return reply(404);
      if (op === "/join") {
        if (r.guest || token === r.host) return reply(409);
        await store.put("room", {...r, guest:token});
        return reply(200,{sdp:r.offer});
      }
      if (op === "/answer") {
        if (r.guest !== token || r.answer) return reply(403);
        await store.put("room", {...r, offer:null, answer:sdp});
        return reply(200);
      }
      if (token !== r.host) return reply(403);
      if (op === "/poll") return reply(200,{sdp:r.answer || ""});
      await store.deleteAll();
      return reply(200);
    });
  }
  async alarm() {
    const r = await this.ctx.storage.get("room");
    if (r && r.expires <= Date.now()) await this.ctx.storage.deleteAll();
    else if (r) await this.ctx.storage.setAlarm(r.expires);
  }
}
