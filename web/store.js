"use strict";

// The authoritative in-memory document store for the local server. Same
// document-path/get/set/update/delete/onSnapshot/acquire semantics as the
// Claude Artifact `db` capability the game script was originally written
// against (see public/shim.js, which is what actually exposes this over a
// websocket as `window.claude`) - update() merges nested objects and
// replaces arrays/scalars wholesale, matching that capability's own
// documented behavior, so the unmodified game script works unchanged
// against either backend.
//
// In-memory only: restarting the server loses all game state. Fine for a
// local/LAN play session; not meant to survive a crash.

function deepMerge(base, patch) {
  var out = Object.assign({}, base);
  Object.keys(patch).forEach(function (k) {
    var v = patch[k];
    if (v !== null && typeof v === "object" && !Array.isArray(v) &&
        base && typeof base[k] === "object" && base[k] !== null && !Array.isArray(base[k])) {
      out[k] = deepMerge(base[k], v);
    } else {
      out[k] = v;
    }
  });
  return out;
}
function clone(v) { return v === undefined ? undefined : JSON.parse(JSON.stringify(v)); }

function SharedStore() {
  this.docs = new Map();
  this.listeners = new Map();
  this.locks = new Map();
}
SharedStore.prototype._snap = function (fullPath) {
  var doc = this.docs.get(fullPath);
  return { exists: doc !== undefined, data: clone(doc) };
};
SharedStore.prototype._notify = function (fullPath) {
  var self = this;
  var cbs = (this.listeners.get(fullPath) || []).slice();
  cbs.forEach(function (cb) { Promise.resolve().then(function () { cb(self._snap(fullPath)); }); });
};
SharedStore.prototype.get = function (fullPath) {
  var self = this;
  return Promise.resolve().then(function () { return self._snap(fullPath); });
};
SharedStore.prototype.set = function (fullPath, data) {
  var self = this;
  return Promise.resolve().then(function () {
    self.docs.set(fullPath, clone(data));
    self._notify(fullPath);
  });
};
SharedStore.prototype.update = function (fullPath, data) {
  var self = this;
  return Promise.resolve().then(function () {
    var existing = self.docs.get(fullPath);
    if (existing === undefined) {
      throw Object.assign(new Error("invalid_argument: update() on a document that does not exist: " + fullPath), { code: "invalid_argument" });
    }
    self.docs.set(fullPath, deepMerge(existing, data));
    self._notify(fullPath);
  });
};
SharedStore.prototype.delete = function (fullPath) {
  var self = this;
  return Promise.resolve().then(function () {
    self.docs.delete(fullPath);
    self._notify(fullPath);
  });
};
// Fires `next` once immediately with the current snapshot, then again on every
// change, matching the real capability's documented onSnapshot contract.
// Returns an unsubscribe function.
SharedStore.prototype.onSnapshot = function (fullPath, next) {
  if (!this.listeners.has(fullPath)) this.listeners.set(fullPath, []);
  this.listeners.get(fullPath).push(next);
  var self = this;
  Promise.resolve().then(function () { next(self._snap(fullPath)); });
  return function () {
    var arr = self.listeners.get(fullPath) || [];
    var idx = arr.indexOf(next);
    if (idx !== -1) arr.splice(idx, 1);
  };
};
// Cooperative short lease, matching the real capability's acquire(): the AI
// turn-driving lock (see public/index.html's aiLockRef) is the only caller.
SharedStore.prototype.acquire = function (fullPath, opts) {
  var now = Date.now();
  var lock = this.locks.get(fullPath);
  if (lock && lock.expiresAt > now && lock.holder !== opts.holder) {
    return Promise.resolve({ acquired: false, expiresAt: new Date(lock.expiresAt).toISOString() });
  }
  var ttl = opts.ttlMs || 30000;
  this.locks.set(fullPath, { holder: opts.holder, expiresAt: now + ttl });
  return Promise.resolve({ acquired: true, holder: opts.holder, expiresAt: new Date(now + ttl).toISOString() });
};

module.exports = { SharedStore: SharedStore };
