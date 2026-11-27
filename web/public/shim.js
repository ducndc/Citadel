// Stands in for the Claude Artifact `db`/`user` capabilities the unmodified
// game script (index.html) was written against, so that script runs
// completely unchanged here - this file is the only thing that's different
// between "hosted on claude.ai" and "hosted by web/server.js". Talks to the
// server over one shared WebSocket using a small request/response + push
// protocol matching the real capabilities' own method shapes closely enough
// that the game script can't tell the difference.
(function () {
  "use strict";

  var ID_KEY = "citadels_local_id";
  var NAME_KEY = "citadels_local_name";

  function randomId() {
    return "local_" + Date.now().toString(36) + "_" + Math.random().toString(36).slice(2, 10);
  }

  var myId = localStorage.getItem(ID_KEY);
  if (!myId) {
    myId = randomId();
    localStorage.setItem(ID_KEY, myId);
  }
  var myName = localStorage.getItem(NAME_KEY);
  if (!myName) {
    myName = (window.prompt("Your name:", "") || "").trim() || "Player";
    localStorage.setItem(NAME_KEY, myName);
  }
  // Stable per-browser color, same role as the real capability's user.me().color.
  var myColor = localStorage.getItem("citadels_local_color");
  if (!myColor) {
    var hue = Math.floor(Math.random() * 360);
    myColor = "hsl(" + hue + ", 55%, 45%)";
    localStorage.setItem("citadels_local_color", myColor);
  }

  var wsUrl = window.CITADELS_SERVER_URL ||
    ((location.protocol === "https:" ? "wss://" : "ws://") + location.host + "/ws");
  var ws = new WebSocket(wsUrl);
  var reqCounter = 0;
  var pending = {};   // reqId -> {resolve, reject}
  var subs = {};      // subId -> next callback

  var openResolve;
  var opened = new Promise(function (resolve) { openResolve = resolve; });
  ws.addEventListener("open", function () {
    ws.send(JSON.stringify({ type: "identify", id: myId, name: myName }));
    openResolve();
  });
  ws.addEventListener("message", function (ev) {
    var msg;
    try { msg = JSON.parse(ev.data); } catch (e) { return; }
    if (msg.type === "result" && pending[msg.reqId]) {
      var p = pending[msg.reqId];
      delete pending[msg.reqId];
      if (msg.error) p.reject(new Error(msg.error));
      else p.resolve(msg);
    } else if (msg.type === "snapshot" && subs[msg.subId]) {
      subs[msg.subId]({ exists: msg.exists, data: function () { return msg.data; } });
    }
  });
  ws.addEventListener("close", function () {
    // Surface the same "the game can't continue" story as a dropped LAN
    // connection in the C++ CLI, rather than leaving a frozen, silent page.
    Object.keys(pending).forEach(function (reqId) {
      pending[reqId].reject(new Error("Connection to the local server was lost."));
    });
    pending = {};
    document.title = "Disconnected - Citadels Night";
  });

  function call(msg) {
    return opened.then(function () {
      return new Promise(function (resolve, reject) {
        var reqId = "r" + (++reqCounter);
        pending[reqId] = { resolve: resolve, reject: reject };
        msg.reqId = reqId;
        ws.send(JSON.stringify(msg));
      });
    });
  }

  function DocRef(fullPath) {
    this.fullPath = fullPath;
    this.id = fullPath.split("/").pop();
    this.path = fullPath;
  }
  DocRef.prototype.get = function () {
    var self = this;
    return call({ type: "get", path: this.fullPath }).then(function (r) {
      return { id: self.id, exists: r.exists, data: function () { return r.data; } };
    });
  };
  DocRef.prototype.set = function (data) { return call({ type: "set", path: this.fullPath, data: data }); };
  DocRef.prototype.update = function (data) { return call({ type: "update", path: this.fullPath, data: data }); };
  DocRef.prototype.delete = function () { return call({ type: "delete", path: this.fullPath }); };
  DocRef.prototype.acquire = function (opts) { return call({ type: "acquire", path: this.fullPath, opts: opts || {} }); };
  DocRef.prototype.onSnapshot = function (next) {
    var subId = "s" + (++reqCounter);
    var fullPath = this.fullPath;
    subs[subId] = next;
    opened.then(function () { ws.send(JSON.stringify({ type: "subscribe", path: fullPath, subId: subId })); });
    return function () {
      delete subs[subId];
      opened.then(function () { ws.send(JSON.stringify({ type: "unsubscribe", subId: subId })); });
    };
  };
  DocRef.prototype.collection = function (sub) { return new CollectionRef(this.fullPath + "/" + sub); };

  function CollectionRef(fullPath) { this.fullPath = fullPath; this.path = fullPath; }
  CollectionRef.prototype.doc = function (id) { return new DocRef(this.fullPath + "/" + id); };

  var db = {
    doc: function (p) { return new DocRef(p); },
    collection: function (p) { return new CollectionRef(p); }
  };

  var user = {
    id: function () { return Promise.resolve(myId); },
    me: function () {
      return Promise.resolve({ id: myId, name: myName, avatarUrl: "", color: myColor, email: null, isOwner: false, canEdit: true });
    },
    profiles: function (ids) {
      var arr = Array.isArray(ids) ? ids : [ids];
      return call({ type: "profiles", ids: arr }).then(function (r) {
        var out = {};
        arr.forEach(function (id) {
          var name = (r.profiles && r.profiles[id]) || "";
          out[id] = { id: id, name: name, avatarUrl: "", color: "#888888", email: null, isMe: id === myId, guest: false, roles: null };
        });
        return out;
      });
    }
  };

  window.claude = {
    use: function (cap) {
      if (cap === "db") return Promise.resolve(db);
      if (cap === "user") return Promise.resolve(user);
      return Promise.resolve(null);
    }
  };
})();
