# ============================================================
#  CRANK ENGINE - Python betik koprusu (crankpy)
#  Profesyonel mod Python betikleri bu modulu kullanir.
#  Ornek:
#    import crankpy
#    crankpy.log("Merhaba!")
#    def tikla(ev):
#        crankpy.banner("Toplandi: " + ev["name"])
#        crankpy.add_score(5)
#    crankpy.on("enter:collect", tikla)
#    crankpy.run()
# ============================================================
import sys
import json

_handlers = {}
_req = 0
_last_inputs = {}

def _send(obj):
    sys.stdout.write(json.dumps(obj) + "\n")
    sys.stdout.flush()

def _readline():
    line = sys.stdin.readline()
    if not line:
        return None
    return line.strip()

def on(event_name, fn):
    """olay dinleyicisi ekle: 'update', 'start', 'enter:collect', 'interact:..."""
    _handlers[event_name] = fn

def log(msg):
    _send({"cmd": "log", "msg": str(msg)})

def banner(text):
    _send({"cmd": "banner", "text": str(text)})

def add_score(n):
    _send({"cmd": "score", "add": int(n)})

def move(ent_id, dx, dy, dz):
    _send({"cmd": "move", "id": int(ent_id), "d": [dx, dy, dz]})

def set_pos(ent_id, x, y, z):
    _send({"cmd": "setpos", "id": int(ent_id), "p": [x, y, z]})

def get_pos(ent_id):
    """varlik konumu; kisa sure bekler"""
    global _req
    _req += 1
    rq = _req
    _send({"cmd": "getpos", "id": int(ent_id), "req": rq})
    # res bekle (aradaki olaylari dagit)
    for _ in range(200):
        line = _readline()
        if line is None:
            return None
        try:
            m = json.loads(line)
        except Exception:
            continue
        if m.get("ev") == "res" and m.get("req") == rq:
            return tuple(m.get("val", [0, 0, 0]))
        _dispatch(m)
    return None

def set_visible(ent_id, v):
    _send({"cmd": "visible", "id": int(ent_id), "v": bool(v)})

def play(sound_path, vol=1.0):
    _send({"cmd": "play", "sound": sound_path, "vol": vol})

def say(who, text):
    """mesaj baloncugu goster (diyalog)"""
    _send({"cmd": "say", "who": str(who), "text": str(text)})

def next_level(scene_path):
    _send({"cmd": "next", "scene": scene_path})

def quit_game():
    _send({"cmd": "quit"})

def input_down(name):
    """son update'ten girdi durumu: 'forward','back','left','right','jump','interact','run'"""
    return bool(_last_inputs.get(name, False))

def score():
    return int(_last_inputs.get("score", 0))

def _dispatch(msg):
    if not isinstance(msg, dict):
        return
    ev = msg.get("ev")
    if ev == "update":
        _last_inputs.update(msg.get("inputs", {}))
    fn = _handlers.get(ev)
    if fn:
        try:
            fn(msg)
        except Exception as e:
            log("betik hatasi: %r" % (e,))
    # joker: enter:* icin 'enter' dinleyicisi
    if ev and ev.startswith("enter:"):
        fn = _handlers.get("enter")
        if fn:
            try:
                fn(msg)
            except Exception as e:
                log("betik hatasi: %r" % (e,))

def run():
    """olay dongusu: motor kapanana kadar dinler"""
    while True:
        line = _readline()
        if line is None:
            break
        if not line:
            continue
        try:
            msg = json.loads(line)
        except Exception:
            continue
        _dispatch(msg)

def run_async():
    """crankpy.run() kullanilmayacaksa: birkaç olayi hemen isle"""
    import select
    r, _, _ = select.select([sys.stdin], [], [], 0)
    if r:
        line = sys.stdin.readline()
        if line:
            try:
                _dispatch(json.loads(line.strip()))
            except Exception:
                pass
