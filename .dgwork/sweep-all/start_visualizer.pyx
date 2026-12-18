# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Web Visualizer & Local Server
=====================================
Integrates the Tri-HNSW graph, Acoustic Compiler, and Resonance Field physics 
with an interactive local HTTP server. Serves the premium visualizer UI at
http://localhost:8000/ and exposes APIs to trigger physics calculations,
traverse layers, and update gauges/tensions in real-time.
"""
import os
import sys
import json
# import webbrowser  # banned - cygemm runtime uses stdlib only
from http.server import HTTPServer, BaseHTTPRequestHandler
import cygemm.snumblits

# Ensure temp_run and root directory are in path
HNSW_GE_ROOT = os.path.dirname(os.path.abspath(__file__))
sys.path.append(HNSW_GE_ROOT)
sys.path.insert(1, os.path.join(HNSW_GE_ROOT, "temp_run"))
sys.path.insert(0, os.path.join(os.path.dirname(HNSW_GE_ROOT), "CCP-C-Cython-Python"))

from ccp.browser import launch_ace_browser
from src.core.tri_hnsw import TriHNSWGraph, ResonanceVector12
from src.physics.resonance_field import ResonanceField
from src.compiler.acoustic_compiler import AcousticCompiler
from src.rendering.native_viewport import NativeViewport
from src.rendering.holographic_renderer import HolographicRenderer


# Global simulation state
world_graph = None
resonance_field = None
compiler = None
node_metadata = {}  # node_id -> {x, y, z, layer, tension, gauge}

def initialize_simulation():
    global world_graph, resonance_field, compiler, node_metadata
    
    print("[SERVER] Initializing Tri-HNSW graph and physics field...")
    world_graph = TriHNSWGraph("hnswge_visual_world")
    
    # 1. Setup material compiler
    compiler = AcousticCompiler()
    material_specs = {
        "steel": {"tension": 1.0, "gauge": 1.0, "string_0_modifier": 0.1, "string_1_modifier": 0.2},
        "wood":  {"tension": 0.6, "gauge": 0.8, "string_6_modifier": 0.3, "string_7_modifier": 0.4},
        "chrome": {"tension": 1.4, "gauge": 1.2, "string_8_modifier": 0.5, "string_9_modifier": 0.6}
    }
    for name, props in material_specs.items():
        peak = [0.0] * 12
        for s in range(12):
            mod = props.get(f"string_{s}_modifier", 0.0)
            peak[s] = 1.0 + mod
        compiler.generate_material_matrix(name, props, peak_res=peak)

    # 2. Add nodes in three layers
    # Layout coordinates (x, y, z)
    nodes_layout = {
        # Sky layer (Z = 12)
        "sky_0": (-10.0, 10.0, 12.0, "sky", "chrome"),
        "sky_1": (10.0, 10.0, 12.0, "sky", "chrome"),
        "sky_2": (0.0, -12.0, 12.0, "sky", "chrome"),
        # Surface layer (Z = 0)
        "surf_0": (-12.0, 12.0, 0.0, "surface", "steel"),
        "surf_1": (12.0, 12.0, 0.0, "surface", "steel"),
        "surf_2": (12.0, -12.0, 0.0, "surface", "steel"),
        "surf_3": (-12.0, -12.0, 0.0, "surface", "steel"),
        # Dungeon layer (Z = -12)
        "dung_0": (-8.0, 8.0, -12.0, "dungeon", "wood"),
        "dung_1": (0.0, 8.0, -12.0, "dungeon", "wood"),
        "dung_2": (8.0, 8.0, -12.0, "dungeon", "wood"),
        "dung_3": (8.0, -8.0, -12.0, "dungeon", "wood"),
        "dung_4": (-8.0, -8.0, -12.0, "dungeon", "wood"),
        "dung_5": (0.0, -8.0, -12.0, "dungeon", "wood")
    }

    # Standard tensions and gauges
    default_tension = [1.0] * 12
    default_gauge = [0.8] * 12
    
    # Custom adjustments for specific materials
    material_tension = {
        "chrome": [1.2, 1.2, 1.0, 1.0, 1.0, 1.0, 1.5, 1.0, 1.0, 1.0, 1.0, 1.0],
        "wood": [0.6, 0.6, 0.8, 1.0, 1.0, 1.0, 1.0, 1.4, 1.2, 1.0, 1.0, 1.0]
    }
    material_gauge = {
        "chrome": [0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 1.5, 0.8, 0.8, 0.8, 0.8, 0.8],
        "wood": [0.8, 0.8, 1.5, 1.0, 1.0, 1.0, 1.0, 0.8, 1.2, 1.0, 1.0, 1.0]
    }

    for name, layout in nodes_layout.items():
        x, y, z, layer, mat = layout
        node = world_graph.add_node(name)
        node.material_id = mat
        
        # Set up a random baseline resonance
        rng = cygemm.snumblits.random.default_rng(seed=hash(name) % 1000)
        res_vals = [0.1] * 12
        res_vals[0] = float(rng.uniform(0.1, 0.5))
        res_vals[6] = float(rng.uniform(0.1, 0.9))
        node.update_resonance(ResonanceVector12(res_vals))
        
        # Populate metadata
        t_vals = material_tension.get(mat, default_tension).copy()
        g_vals = material_gauge.get(mat, default_gauge).copy()
        
        # Populate default entities list based on layer
        if layer == "sky":
            ents = ["StaticMesh:CloudPlatform", "SkyHighwayAnchor"]
        elif layer == "surface":
            ents = ["PlayerStart" if name == "surf_0" else "LightSource:Lantern", "StaticMesh:StoneWall"]
        else:
            ents = ["StaticMesh:DungeonFloor", "MonsterSpawner:Wraith" if name == "dung_2" else "Chest:Common"]
            
        node_metadata[name] = {
            "x": x, "y": y, "z": z,
            "layer": layer,
            "tension": t_vals,
            "gauge": g_vals,
            "entities": ents
        }

    # 3. Create topological links
    # Sky Layer: meta loops
    world_graph.link("sky_0", "sky_1", "meta")
    world_graph.link("sky_1", "sky_2", "meta")
    world_graph.link("sky_2", "sky_0", "meta")
    
    # Surface Layer: local highway square
    world_graph.link("surf_0", "surf_1", "local")
    world_graph.link("surf_1", "surf_2", "local")
    world_graph.link("surf_2", "surf_3", "local")
    world_graph.link("surf_3", "surf_0", "local")

    # Dungeon Layer: local ring
    world_graph.link("dung_0", "dung_1", "local")
    world_graph.link("dung_1", "dung_2", "local")
    world_graph.link("dung_2", "dung_3", "local")
    world_graph.link("dung_3", "dung_5", "local")
    world_graph.link("dung_5", "dung_4", "local")
    world_graph.link("dung_4", "dung_0", "local")

    # Vertical bridge connections
    # Sky -> Surface (meta)
    world_graph.link("surf_0", "sky_0", "meta")
    world_graph.link("surf_1", "sky_1", "meta")
    world_graph.link("surf_3", "sky_2", "meta")

    # Surface -> Dungeon (meta)
    world_graph.link("dung_0", "surf_0", "meta")
    world_graph.link("dung_2", "surf_1", "meta")
    world_graph.link("dung_3", "surf_2", "meta")
    world_graph.link("dung_4", "surf_3", "meta")

    # 4. Initialize Physics Resonance Field with real hardware DSP to match the viewport test
    resonance_field = ResonanceField("visual_physics_shard", use_hardware_dsp=True)
    resonance_field.sync_nodes(list(world_graph.nodes.values()))


def serialize_graph():
    serialized = {"nodes": {}, "chrono_events": []}
    for name, node in world_graph.nodes.items():
        meta = node_metadata[name]
        
        # Build local & meta edge lists
        local_edges = sorted(list(node.local_edges))
        meta_edges = sorted(list(node.meta_edges))
        
        serialized["nodes"][name] = {
            "x": meta["x"],
            "y": meta["y"],
            "z": meta["z"],
            "layer": meta["layer"],
            "material_id": node.material_id,
            "local_edges": local_edges,
            "meta_edges": meta_edges,
            "resonance_vector": node.resonance_vector.to_list(),
            "tension": meta["tension"],
            "gauge": meta["gauge"],
            "entities": meta.get("entities", [])
        }
    return serialized


# ---------------------------------------------------------------------------
# Native wave-wash studio
#
# The frame is rendered by the C engine in src/native (studio render -> PPM).
# Python only converts the PPM to PNG and frames it; no JS, no WebGL, no GPU.
# ---------------------------------------------------------------------------
STUDIO_PAGE = """<!doctype html>
<html><head><meta charset="utf-8">
<title>HNSW-GE Wave Studio (native)</title>
<meta http-equiv="refresh" content="2">
<style>
  html,body{margin:0;height:100%;background:#05080e;color:#8fb8cf;
            font:13px/1.5 ui-monospace,Menlo,Consolas,monospace}
  header{padding:10px 16px;border-bottom:1px solid #16293a;display:flex;
         gap:14px;align-items:baseline}
  header b{color:#e6f4ff;letter-spacing:.08em;text-transform:uppercase;font-size:12px}
  main{display:grid;place-items:center;height:calc(100% - 46px)}
  img{max-width:100%;max-height:100%;image-rendering:auto;
      box-shadow:0 0 60px #0a2b44 inset}
  a{color:#5fd0ff;text-decoration:none}
</style></head>
<body>
<header><b>Wave Studio</b>
  <span>native C wave wash &middot; refreshes every 2s</span>
  <span style="margin-left:auto"><a href="/">graph view</a></span>
</header>
<main><img src="/studio.png" alt="native wave wash frame"></main>
</body></html>"""


def render_native_studio_png(width=1280, height=720):
    """Render one frame with src/native/build/studio and return PNG bytes."""
    import subprocess
    import tempfile
    import time

    studio = os.path.join(HNSW_GE_ROOT, "src", "native", "build", "studio")
    if not os.path.exists(studio):
        return None

    try:
        sys.path.insert(0, HNSW_GE_ROOT)
        from src.native.ppm2png import png_bytes, read_ppm
    except Exception:
        return None

    scene = os.path.join(HNSW_GE_ROOT, "artifacts", "native", "demo.wws")
    try:
        os.makedirs(os.path.dirname(scene), exist_ok=True)
        if not os.path.exists(scene):
            subprocess.run([studio, "scene", scene], check=False,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                           timeout=20)
        with tempfile.TemporaryDirectory() as tmp:
            ppm = os.path.join(tmp, "frame.ppm")
            phase = "%.3f" % (time.time() % 6.0)
            proc = subprocess.run(
                [studio, "render", scene, ppm, str(width), str(height), phase],
                check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                timeout=30,
            )
            if proc.returncode != 0 or not os.path.exists(ppm):
                return None
            w, h, rgb = read_ppm(ppm)
            return png_bytes(w, h, rgb)
    except Exception:
        return None


class VisualizerHTTPHandler(BaseHTTPRequestHandler):
    def log_message(self, format, *args):
        # Suppress logging standard requests to keep console output clean
        return

    def do_GET(self):
        if self.path in ("/", "/index.html", "/hnsw_visualizer.html"):
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            with open("hnsw_visualizer.html", "rb") as f:
                self.wfile.write(f.read())
        elif self.path == "/editor":
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            
            # Load and render WebDSL visual component through the versioned Ace runtime contract
            from src.ui.script_editor import ccp_render_ace_component, CCP_NATIVE_WEB_ARTIFACTS
            markup = ccp_render_ace_component("VisualEditor", backend="ace-native-browser-shell")
            style = CCP_NATIVE_WEB_ARTIFACTS["VisualEditor"]["style"]
            
            html_page = f"""<!DOCTYPE html>
<html>
<head>
    <title>HNSW-GE Visual Scriptograph Editor (HyperSurface)</title>
    <style>
        * {{ box-sizing: border-box; margin: 0; padding: 0; }}
        body, html {{ width: 100%; height: 100%; overflow: hidden; font-family: 'Outfit', sans-serif; }}
        {style}
    </style>
</head>
<body>
    {markup}
    <script>
        console.log("HyperSurface Visual Editor Loaded successfully!");
    </script>
</body>
</html>"""
            self.wfile.write(html_page.encode("utf-8"))
        elif self.path == "/studio":
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            self.wfile.write(STUDIO_PAGE.encode("utf-8"))
        elif self.path == "/studio.png":
            png = render_native_studio_png()
            if png is None:
                self.send_response(503)
                self.send_header("Content-Type", "text/plain")
                self.end_headers()
                self.wfile.write(b"native studio not built: make -f src/native/Makefile")
            else:
                self.send_response(200)
                self.send_header("Content-Type", "image/png")
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(png)
        elif self.path == "/api/graph":
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            data = serialize_graph()
            self.wfile.write(json.dumps(data).encode("utf-8"))
        elif self.path.startswith("/api/search"):
            # Greedy Search Traversal Query
            from urllib.parse import urlparse, parse_qs
            parsed = urlparse(self.path)
            params = parse_qs(parsed.query)
            
            start = params.get("start", ["sky_0"])[0]
            target = params.get("target", ["dung_3"])[0]
            
            # Simple HNSW Greedy search traversal simulation
            path = [start]
            log = [f"Entry point established at {start} (SKY)"]
            
            current = start
            steps = 0
            while current != target and steps < 10:
                node = world_graph.nodes.get(current)
                if not node:
                    break
                # Get all neighbors
                neighbors = list(node.local_edges) + list(node.meta_edges)
                if not neighbors:
                    break
                
                # Choose neighbor closest to target coordinate distance
                target_meta = node_metadata[target]
                best_neighbor = None
                best_dist = cygemm.snumblits.inf
                
                for n_id in neighbors:
                    meta = node_metadata[n_id]
                    dist = cygemm.snumblits.sqrt(
                        (meta["x"] - target_meta["x"])**2 +
                        (meta["y"] - target_meta["y"])**2 +
                        (meta["z"] - target_meta["z"])**2
                    )
                    if dist < best_dist and n_id not in path:
                        best_dist = dist
                        best_neighbor = n_id
                        
                if best_neighbor is None:
                    break
                    
                current = best_neighbor
                path.append(current)
                meta = node_metadata[current]
                log.append(f"Traverse edge to {current} ({meta['layer'].upper()})")
                steps += 1
                
            if current == target:
                log.append(f"Target successfully located: {target}")
            else:
                log.append("Traversal halted - local minimum reached.")
                
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(json.dumps({"path": path, "log": log}).encode("utf-8"))
        else:
            self.send_response(404)
            self.end_headers()

    def do_POST(self):
        content_length = int(self.headers["Content-Length"])
        post_data = self.rfile.read(content_length)
        req_json = json.loads(post_data.decode("utf-8"))

        if self.path == "/api/trigger":
            node_id = req_json.get("node_id")
            
            # Spike the selected node's resonance
            node = world_graph.nodes.get(node_id)
            if node:
                res_vals = [0.1] * 12
                # Spike strings: 0 (X), 6 (EM), and 8 (Thermal)
                res_vals[0] = 0.9
                res_vals[6] = 0.95
                res_vals[8] = 0.8
                node.update_resonance(ResonanceVector12(res_vals))
                
                # Re-sync and execute physics superposition loop
                resonance_field.sync_nodes(list(world_graph.nodes.values()))
                
                # Capture standard output printed logs (Peak detection warnings)
                import io
                captured_stdout = io.StringIO()
                old_stdout = sys.stdout
                sys.stdout = captured_stdout
                
                try:
                    resonance_field.apply_superposition(compiler, list(world_graph.nodes.values()))
                finally:
                    sys.stdout = old_stdout
                
                output_log = captured_stdout.getvalue()
                peak_hit = "[PEAK]" in output_log
                matched_mat = "default"
                if peak_hit:
                    # Parse material out of printed peak log line
                    # Example: Node node_0 resonated at material steel peak!
                    for line in output_log.split("\n"):
                        if " resonated at material " in line:
                            matched_mat = line.split(" resonated at material ")[1].split(" peak")[0]
                            break
                
                # Sync back resonance vector values to local metadata for GUI
                for name, n in world_graph.nodes.items():
                    current_res = resonance_field.get_node_resonance(name)
                    n.update_resonance(ResonanceVector12(current_res))

                response_data = {
                    "graph": serialize_graph(),
                    "peak_hit": peak_hit,
                    "material_id": matched_mat
                }
            else:
                response_data = {"graph": serialize_graph(), "peak_hit": False}

            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(json.dumps(response_data).encode("utf-8"))

        elif self.path == "/api/update_node":
            node_id = req_json.get("node_id")
            
            # Spawn the node on the server if it does not exist yet (e.g. added via editor)
            node = world_graph.nodes.get(node_id)
            if not node:
                node = world_graph.add_node(node_id)
                node.material_id = req_json.get("material_id", "steel")
                node_metadata[node_id] = {
                    "x": float(req_json.get("x", 0.0)),
                    "y": float(req_json.get("y", 0.0)),
                    "z": float(req_json.get("z", 0.0)),
                    "layer": req_json.get("layer", "surface"),
                    "tension": [1.0] * 12,
                    "gauge": [0.8] * 12,
                    "entities": []
                }
            
            # Update values if present in request payload
            if "x" in req_json: node_metadata[node_id]["x"] = float(req_json["x"])
            if "y" in req_json: node_metadata[node_id]["y"] = float(req_json["y"])
            if "z" in req_json: node_metadata[node_id]["z"] = float(req_json["z"])
            if "material_id" in req_json: node.material_id = req_json["material_id"]
            if "entities" in req_json: node_metadata[node_id]["entities"] = req_json["entities"]
            
            # Update tension and gauge profiles
            t_vals = req_json.get("tension")
            g_vals = req_json.get("gauge")
            if t_vals: node_metadata[node_id]["tension"] = t_vals
            if g_vals: node_metadata[node_id]["gauge"] = g_vals
            
            # Handle edge updates (local and meta)
            if "local_edges" in req_json:
                node.local_edges = set(req_json["local_edges"])
                for neighbor in node.local_edges:
                    neigh_node = world_graph.nodes.get(neighbor)
                    if neigh_node:
                        neigh_node.local_edges.add(node_id)
            if "meta_edges" in req_json:
                node.meta_edges = set(req_json["meta_edges"])
                for neighbor in node.meta_edges:
                    neigh_node = world_graph.nodes.get(neighbor)
                    if neigh_node:
                        neigh_node.meta_edges.add(node_id)
            
            # Recalibrate material matrix if physical tension/gauge properties change
            if t_vals and g_vals:
                mat_id = node.material_id
                if mat_id in compiler.material_library:
                    props = {"tension": sum(t_vals)/12.0, "gauge": sum(g_vals)/12.0}
                    compiler.generate_material_matrix(mat_id, props, peak_res=[1.0]*12)
            
            # Re-sync nodes list in the active resonance field
            resonance_field.sync_nodes(list(world_graph.nodes.values()))
            
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"OK")
        elif self.path == "/api/compile_blueprint":
            graph_id = req_json.get("graph_id", "default_graph")
            nodes_data = req_json.get("nodes", {})
            links_data = req_json.get("links", [])
            
            from src.ui.script_editor import BlueprintGraph
            
            bg = BlueprintGraph(graph_id)
            for n_id, n_info in nodes_data.items():
                node = bg.add_node(n_id, n_info.get("type", "generic"), n_info.get("language", "ccp"))
                node.update_code(n_info.get("code", ""))
                node.position = n_info.get("position", {"x": 0, "y": 0})
                
            for link in links_data:
                bg.link_nodes(
                    link["from_node"], link["from_pin"],
                    link["to_node"], link["to_pin"]
                )
                
            compiled_code = bg.compile_graph()
            
            # Save the compiled blueprint source code directly into the workspace
            out_file = os.path.join(HNSW_GE_ROOT, "src", "ui", "compiled_blueprint.ccp")
            with open(out_file, "w", encoding="utf-8") as f:
                f.write(compiled_code)
                
            # Trigger transpilation to Python target immediately
            # Simulating live hot-swappable transpile watch mode
            try:
                import subprocess
                ccp_dir = os.path.join(os.path.dirname(HNSW_GE_ROOT), "CCP-C-Cython-Python")
                blueprint_py = os.path.join(HNSW_GE_ROOT, "temp_run", "src", "ui", "compiled_blueprint.py")
                blueprint_pyx = os.path.join(HNSW_GE_ROOT, "temp_run", "src", "ui", "compiled_blueprint.pyx")
                cmd = f"import sys; sys.path.insert(0, {repr(ccp_dir)}); from ccp.__main__ import main; main([{repr(out_file)}, '--py', {repr(blueprint_py)}, '--pyx', {repr(blueprint_pyx)}])"
                subprocess.run([
                    "python", "-c", cmd
                ], capture_output=True, text=True)
                compile_success = True
                compile_err = ""
            except Exception as e:
                compile_success = False
                compile_err = str(e)
                
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(json.dumps({
                "success": compile_success,
                "error": compile_err,
                "code": compiled_code
            }).encode("utf-8"))
        else:
            self.send_response(404)
            self.end_headers()


def main():
    initialize_simulation()
    
    port = 8000
    httpd = None
    while port < 8100:
        try:
            server_address = ("", port)
            httpd = HTTPServer(server_address, VisualizerHTTPHandler)
            break
        except OSError as e:
            # Check for permission or address in use errors
            print(f"[SERVER] Port {port} is busy or forbidden ({e}), trying next one...")
            port += 1
            
    if not httpd:
        print("[SERVER] Error: Could not find any available port in range 8000-8100.")
        return

    try:
        print("\n" + "=" * 70)
        print("  HNSW-GE TOPOLOGICAL VIEWPORT & WAVE RESONANCE SIMULATOR")
        print("=" * 70)
        print(f"  Local server started successfully at http://localhost:{port}/")
        print("  Auto-launching default web browser client...")
        print("  Press Ctrl+C to stop the server.")
        print("=" * 70 + "\n")
        
        # Start HTTP server in a background thread so GUI can run on main thread
        import threading
        server_thread = threading.Thread(target=httpd.serve_forever, daemon=True)
        server_thread.start()
        
        # Start web browser
        print("  Launching Ace Browser standalone shell...")
        browser_thread = threading.Thread(target=launch_ace_browser, args=(f"http://localhost:{port}/editor",), kwargs={"title": "HNSW-GE Scriptograph Editor"}, daemon=True)
        browser_thread.start()
        
        # Native GPU Viewport Integration (Removed)
        # The user requested WASD inside the web editor rather than a secondary popup window.
        print("  Visualizer server is running on the main thread...")
        
        # We still need the main physics loop to run!
        import time
        while True:
            resonance_field.apply_superposition(compiler, list(world_graph.nodes.values()))
            time.sleep(0.016)
    except KeyboardInterrupt:
        print("\n[SERVER] Stopping visualizer local server...")
    except Exception as e:
        import traceback
        traceback.print_exc()
        print(f"\n[SERVER] Failed to start server: {e}")


if __name__ == "__main__":
    main()
