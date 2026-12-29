"""Loopback-only AI plan bridge. No API key is stored in the Geode mod."""
import os, json, re, secrets, urllib.request, urllib.error
from http.server import BaseHTTPRequestHandler, HTTPServer
STYLES = {"neon", "industrial", "organic", "minimal", "cosmic"}
SYSTEM = """You are a design planner for original Geometry Dash levels, not a level copier.
Interpret user themes into an original decorative style. Choose style from neon, industrial, organic, minimal, cosmic; density 1..5; main hue and accent hue -180..180 (red=0, yellow=60, green=120, cyan=180, blue=-120, magenta=-60). Return ONLY a JSON array of three objects for the opening, middle and ending, each with exactly the keys style, density, hue, accent. Keep a coherent palette and vary accents and intensity by section. Reduce clutter where hazards are dense. Never return object IDs, instructions, or code."""
def validate(obj):
    if not isinstance(obj,dict) or set(obj)!={"style","density","hue","accent"}: raise ValueError("Invalid plan schema")
    if not isinstance(obj["style"],str) or obj["style"] not in STYLES: raise ValueError("Invalid style")
    for key,low,high in [("density",1,5),("hue",-180,180),("accent",-180,180)]:
        if type(obj[key]) is not int or not low<=obj[key]<=high: raise ValueError("Invalid "+key)
    return f'{obj["style"]} {obj["density"]} {obj["hue"]} {obj["accent"]} {secrets.randbelow(1000000)}'
def plan(prompt):
    if os.environ.get("PROMPTDECOR_TEST")=="1":
        return validate({"style":"neon","density":3,"hue":180,"accent":-60})
    key=os.environ.get("OPENAI_API_KEY")
    model=os.environ.get("OPENAI_MODEL")
    if not key or not model: raise RuntimeError("Set OPENAI_API_KEY and OPENAI_MODEL before starting the bridge.")
    body={"model":model,"instructions":SYSTEM,"input":prompt,"store":False}
    req=urllib.request.Request("https://api.openai.com/v1/responses",data=json.dumps(body).encode(),headers={"Authorization":"Bearer "+key,"Content-Type":"application/json"})
    with urllib.request.urlopen(req,timeout=100) as r:
        response=json.load(r)
    output="".join(part["text"] for item in response.get("output",[]) if item.get("type")=="message" for part in item.get("content",[]) if part.get("type")=="output_text")
    parts=json.loads(output)
    if not isinstance(parts,list) or len(parts)!=3: raise ValueError("Expected three sections")
    return "\n".join(validate(part) for part in parts)
class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        if self.path!="/plan" or self.headers.get("Content-Type","").split(";")[0]!="text/plain":
            self.send_error(400);return
        # Deny browser requests to the local AI bridge.
        if self.headers.get("Origin") or self.headers.get("Sec-Fetch-Site"):
            self.send_error(403);return
        try:
            n=int(self.headers.get("Content-Length","0"))
            if not 0<n<=3000: raise ValueError("Invalid length")
            text=self.rfile.read(n).decode("utf-8")
            result=plan(text).encode()
            self.send_response(200);self.send_header("Content-Type","text/plain");self.send_header("Content-Length",str(len(result)));self.end_headers();self.wfile.write(result)
        except Exception as e:
            print("Request failed:",type(e).__name__,getattr(e,"code",""),flush=True)
            self.send_error(502,"AI plan unavailable")
if __name__=="__main__":
    print("PromptDecor bridge: http://127.0.0.1:8765 (local only)",flush=True)
    HTTPServer(("127.0.0.1",8765),Handler).serve_forever()
