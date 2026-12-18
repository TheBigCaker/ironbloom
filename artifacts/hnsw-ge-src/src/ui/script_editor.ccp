/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

# C:\HNSW-GE\src\ui\script_editor.ccp

@both
from typing import Dict, List, Any, Optional

class ScriptNode:
    """Represents a visual Blueprint node containing logic bindings."""
    def __init__(self, node_id: str, node_type: str, language: str = "ccp"):
        self.node_id = node_id
        self.node_type = node_type
        self.language = language
        self.code_body = ""
        self.inputs = {}
        self.outputs = {}
        self.position = {"x": 0, "y": 0}

    def update_code(self, code: str):
        self.code_body = code

    def add_connection(self, pin_name: str, target_node_id: str, target_pin_name: str, direction: str = "input"):
        if direction == "input":
            self.inputs[pin_name] = {"target_node": target_node_id, "target_pin": target_pin_name}
        else:
            self.outputs[pin_name] = {"target_node": target_node_id, "target_pin": target_pin_name}

    def to_dict(self) -> Dict[str, Any]:
        return {
            "node_id": self.node_id,
            "node_type": self.node_type,
            "language": self.language,
            "code_body": self.code_body,
            "inputs": self.inputs,
            "outputs": self.outputs,
            "position": self.position
        }


class BlueprintGraph:
    """Manages the visual blueprint connections and code translation logic."""
    def __init__(self, graph_id: str):
        self.graph_id = graph_id
        self.nodes: Dict[str, ScriptNode] = {}

    def add_node(self, node_id: str, node_type: str, language: str = "ccp") -> ScriptNode:
        node = ScriptNode(node_id, node_type, language)
        self.nodes[node_id] = node
        return node

    def link_nodes(self, from_node: str, from_pin: str, to_node: str, to_pin: str):
        if from_node in self.nodes and to_node in self.nodes:
            self.nodes[from_node].add_connection(from_pin, to_node, to_pin, direction="output")
            self.nodes[to_node].add_connection(to_pin, from_node, from_pin, direction="input")

    def compile_graph(self) -> str:
        visited = set()
        order = []

        def visit(n_id):
            if n_id in visited:
                return
            visited.add(n_id)
            node = self.nodes.get(n_id)
            if node:
                for pin, conn in node.inputs.items():
                    parent_id = conn["target_node"]
                    visit(parent_id)
                order.append(n_id)

        for n_id in self.nodes:
            visit(n_id)

        compiled_lines = []
        compiled_lines.append("# Auto-generated from HNSW-GE Blueprint Visual Editor")
        compiled_lines.append("@both")
        compiled_lines.append("def execute_blueprint_loop(resonance_inputs: list) -> dict:")
        compiled_lines.append("    results = {}")
        compiled_lines.append("    # Initialize inputs")
        compiled_lines.append("    results['resonance_in'] = resonance_inputs")
        
        for n_id in order:
            node = self.nodes[n_id]
            compiled_lines.append(f"    # Node: {n_id} ({node.node_type} - {node.language})")
            
            if node.language in ("ccp", "python", "py"):
                lines = [f"        {l}" for l in node.code_body.strip().split("\n")]
                body_str = "\n".join(lines)
                compiled_lines.append(f"    def run_{n_id}(inputs: dict) -> dict:")
                compiled_lines.append(body_str if node.code_body else "        return {}")
                
                input_mapping = []
                for pin, conn in node.inputs.items():
                    parent_node = conn["target_node"]
                    parent_pin = conn["target_pin"]
                    input_mapping.append(f"'{pin}': results.get('{parent_node}', {{}}).get('{parent_pin}', 0.0)")
                
                inputs_str = "{" + ", ".join(input_mapping) + "}"
                compiled_lines.append(f"    results['{n_id}'] = run_{n_id}({inputs_str})")
            else:
                compiled_lines.append(f"    # Polyglot wrapper for {node.language}")
                compiled_lines.append(f"    results['{n_id}'] = {{'result': 'polyglot_mock_success'}}")

        compiled_lines.append("    return results")
        compiled_lines.append("@end")
        return "\n".join(compiled_lines)
@end

@web
component VisualEditor
    node div class=ue5-container id=main-container
        # 1. Menu Bar / Header
        node div class=ue5-header
            node div class=header-left
                node img class=ue5-logo src="https://raw.githubusercontent.com/EpicGames/UnrealEngine/release/Engine/Content/Slate/Identifiers/UnrealEngineLogo.png" alt="UE Logo" width=24 height=24
                endnode
                node div class=project-title
                    text "HNSW_GE_WORLD_EDITOR (HYPERSURFACE MODE)"
                endnode
                node div class=menu-item-text
                    text "File"
                endnode
                node div class=menu-item-text
                    text "Edit"
                endnode
                node div class=menu-item-text
                    text "Window"
                endnode
                node div class=menu-item-text
                    text "Tools"
                endnode
            endnode
            node div class=header-center
                node button class="mode-btn mode-btn-active" id=mode-select-btn
                    text "SELECT MODE"
                endnode
                node button class=mode-btn id=mode-landscape-btn
                    text "MODELING"
                endnode
                node button class=mode-btn id=mode-foliage-btn
                    text "TOPOLOGY"
                endnode
            endnode
            node div class=header-right
                node button class=play-btn id=toolbar-play-btn
                    text "▶ PLAY"
                endnode
                node button class=stop-btn id=toolbar-stop-btn
                    text "■ STOP"
                endnode
            endnode
        endnode

        # Horizontal separator line
        node div class=h-divider
        endnode

        # 2. Main Work Area (Workspace)
        node div class=ue5-workspace
            # Left Panel (Place Actors & Blueprint Variables)
            node div class=left-panel
                node div class=tab-header-row
                    node button class="panel-tab panel-tab-active" id=tab-btn-place-actors
                        text "PLACE ACTORS"
                    endnode
                    node button class=panel-tab id=tab-btn-variables
                        text "BLUEPRINT VARS"
                    endnode
                endnode
                
                node div class=h-divider
                endnode

                # Tab Content 1: Place Actors
                node div class="tab-content tab-content-active" id=panel-place-actors
                    node div class=panel-section-title
                        text "BASIC ENTITIES"
                    endnode
                    node div class=actor-list
                        node div class="actor-item type-sky material-chrome"
                            text "Sky Node (Chrome)"
                        endnode
                        node div class="actor-item type-surface material-steel"
                            text "Surface Node (Steel)"
                        endnode
                        node div class="actor-item type-dungeon material-wood"
                            text "Dungeon Node (Wood)"
                        endnode
                    endnode
                endnode
                
                # Tab Content 2: Variables
                node div class=tab-content id=panel-variables
                    node div class=variable-manager
                        node button class=action-btn id=add-variable-btn
                            text "+ ADD VARIABLE"
                        endnode
                        node div class=variables-list id=vars-list-container
                        endnode
                    endnode
                endnode
            endnode

            # Vertical separator line
            node div class=v-divider
            endnode

            # Center Area: Viewport / 2D Map Grid
            node div class=center-area
                node div class=tab-header-row
                    node button class="viewport-tab viewport-tab-active" id=tab-btn-3d-viewport
                        text "3D VIEWPORT"
                    endnode
                    node button class=viewport-tab id=tab-btn-blueprint-graph
                        text "2D TOPOLOGICAL MAP"
                    endnode
                endnode

                node div class=h-divider
                endnode

                # Center Tab Content 1: 3D Viewport
                node div class="viewport-container viewport-container-active" id=viewport-3d-pane
                    node canvas class=viewport-3d id=viewport3d
                    endnode
                    
                    node div class=viewport-overlay
                        node div class=overlay-label
                            text "LIT / PERSPECTIVE"
                        endnode
                        node button class=overlay-btn id=btn-reset-cam
                            text "RESET CAMERA"
                        endnode
                    endnode
                endnode

                # Center Tab Content 2: 2D Topological Map
                node div class=viewport-container id=viewport-blueprint-pane
                    node div class=blueprint-canvas id=editor-canvas
                        node svg class=connections-svg id=editor-connections-layer
                        endnode
                        node div class=node-layer id=editor-nodes-layer
                        endnode
                        
                        node div class=context-menu id=canvas-context-menu
                            node input class=menu-search id=menu-search-input placeholder="Search actions..."
                            endnode
                            node div class=menu-items id=menu-items-list
                            endnode
                        endnode
                    endnode
                endnode
            endnode

            # Vertical separator line
            node div class=v-divider
            endnode

            # Right Panel: Outliner & Details
            node div class=right-panel
                node div class=panel-section-title
                    text "OUTLINER (WORLD PARTITION)"
                endnode
                node div class=outliner-container id=world-outliner
                endnode
                
                node div class=h-divider
                endnode

                # Right Panel: Selected Actor Details Grid
                node div class=panel-section-title
                    text "DETAILS"
                endnode
                node div class=details-container id=selected-actor-details
                    node div class=empty-details-text
                        text "Select an Actor to view details"
                    endnode
                endnode
            endnode
        endnode

        # Horizontal separator line
        node div class=h-divider
        endnode

        # 3. Bottom Panel (Console Output Log + Content Drawer + Oscilloscope + Chrono-HNSW)
        node div class=bottom-panel
            node div class=tab-header-row
                node button class="bottom-tab bottom-tab-active" id=tab-btn-content-drawer
                    text "CONTENT DRAWER"
                endnode
                node button class=bottom-tab id=tab-btn-output-log
                    text "OUTPUT LOG"
                endnode
                node button class=bottom-tab id=tab-btn-oscilloscope
                    text "RESONANCE OSCILLOSCOPE"
                endnode
                node button class=bottom-tab id=tab-btn-chrono-hnsw
                    text "CHRONO-HNSW TIMELINE"
                endnode
            endnode

            node div class=h-divider
            endnode

            # Bottom Content 1: Content Drawer
            node div class="bottom-tab-content bottom-tab-content-active" id=bottom-content-drawer
                node div class=content-drawer-layout
                    node div class=folder-tree
                        node div class="folder-item folder-item-active"
                            text "📂 Content"
                        endnode
                        node div class=folder-item
                            text "  📁 Blueprints"
                        endnode
                        node div class=folder-item
                            text "  📁 PhysicsMaterials"
                        endnode
                    endnode
                    
                    node div class=asset-grid
                        node div class=asset-card id=asset-compile-btn
                            node div class=asset-icon
                                text "⚙"
                            endnode
                            node div class=asset-name
                                text "Compile Graph"
                            endnode
                        endnode
                        node div class=asset-card id=asset-blueprint-file
                            node div class=asset-icon
                                text "☵"
                            endnode
                            node div class=asset-name
                                text "ExecuteFlow.ccp"
                            endnode
                        endnode
                    endnode
                endnode
            endnode

            # Bottom Content 2: Output Log
            node div class=bottom-tab-content id=bottom-output-log
                node div class=console-output id=console-output-log
                    node div class=console-line-info
                        text "[INFO] Unreal Engine HNSW-GE World Editor loaded successfully."
                    endnode
                endnode
            endnode

            # Bottom Content 3: Oscilloscope
            node div class=bottom-tab-content id=bottom-oscilloscope
                node div class=oscilloscope-panel
                    node canvas class=osc-canvas id=oscilloscope
                    endnode
                endnode
            endnode

            # Bottom Content 4: Chrono-HNSW Timeline
            node div class=bottom-tab-content id=bottom-chrono-hnsw
                node div class=timeline-container-layout
                    node div class=timeline-controls
                        node button class=action-btn id=btn-timeline-rewind
                            text "⏮ REWIND"
                        endnode
                        node button class=action-btn id=btn-timeline-play
                            text "▶ PLAY HISTORY"
                        endnode
                        node button class=action-btn id=btn-timeline-pause
                            text "⏸ PAUSE"
                        endnode
                        node button class=action-btn id=btn-timeline-clear
                            text "🗑 CLEAR"
                        endnode
                    endnode
                    node div class=timeline-slider-bar-container
                        node input class=timeline-slider id=timeline-scrubber type=range min=0 max=0 value=0
                        endnode
                        node div class=timeline-label id=timeline-status-label
                            text "No ticks recorded. Strike nodes to record states."
                        endnode
                    endnode
                endnode
            endnode
        endnode

        # Client Logic script block
        node script
            text "const canvas = document.getElementById('editor-canvas');"
            text "const nodesLayer = document.getElementById('editor-nodes-layer');"
            text "const svgLayer = document.getElementById('editor-connections-layer');"
            text "const ctxMenu = document.getElementById('canvas-context-menu');"
            text "const searchInput = document.getElementById('menu-search-input');"
            text "const menuList = document.getElementById('menu-items-list');"
            text "const varsContainer = document.getElementById('vars-list-container');"
            text "const canvas3d = document.getElementById('viewport3d');"
            text "let dragNode = null;"
            text "let dragOffset = { x: 0, y: 0 };"
            text "let selectedNodeId = null;"
            text "let pan = { x: 0, y: 0 };"
            text "let zoom = 1.0;"
            text "let isPanning = false;"
            text "let startPan = { x: 0, y: 0 };"
            text "let graphData = { nodes: {} };"
            text "let activeRipples = [];"
            text "let angleX = 0.5;"
            text "let angleY = 0.6;"
            text "let viewportZoom = 1.0;"
            text "let isDraggingViewport = false;"
            text "let startMousePos = { x: 0, y: 0 };"
            text "let oscCanvas = null;"
            text "let oscCtx = null;"
            
            # Chrono-HNSW state arrays
            text "let chronoHistory = [];"
            text "let isPlayingHistory = false;"
            text "let historyPlayInterval = null;"
            
            # Level Streaming Active Target Node
            text "let playerActiveNodeId = 'surf_0';"
            
            # Local virtual variables store for backward compatibility
            text "let variables = {};"
            text "let varCounter = 0;"

            # Visual Log Console
            text "function logToOutputConsole(message, type = 'info') {"
            text "    const consoleLog = document.getElementById('console-output-log');"
            text "    if (!consoleLog) return;"
            text "    const line = document.createElement('div');"
            text "    if (type === 'warn') {"
            text "        line.className = 'console-line-warn';"
            text "    } else if (type === 'err') {"
            text "        line.className = 'console-line-err';"
            text "    } else {"
            text "        line.className = 'console-line-info';"
            text "    }"
            text "    const time = new Date().toLocaleTimeString();"
            text "    line.innerText = '[' + time + '] ' + message;"
            text "    consoleLog.appendChild(line);"
            text "    consoleLog.scrollTop = consoleLog.scrollHeight;"
            text "}"

            # API interaction & state loading
            text "function loadGraphState() {"
            text "    fetch('/api/graph')"
            text "    .then(r => r.json())"
            text "    .then(data => {"
            text "        graphData = data;"
            text "        logToOutputConsole('[SYSTEM] Loaded world HNSW index with ' + Object.keys(data.nodes).length + ' nodes.');"
            
            # Infer active player start node from PlayerStart entity presence
            text "        Object.keys(data.nodes).forEach(id => {"
            text "            if (data.nodes[id].entities && data.nodes[id].entities.includes('PlayerStart')) {"
            text "                playerActiveNodeId = id;"
            text "            }"
            text "        });"
            
            text "        updateLevelStreaming();"
            text "    })"
            text "    .catch(err => {"
            text "        logToOutputConsole('[ERROR] Failed to load simulation graph state: ' + err.message, 'err');"
            text "    });"
            text "}"

            # Level Streaming calculations based on graph topology adjacency
            text "function updateLevelStreaming() {"
            text "    Object.keys(graphData.nodes).forEach(id => {"
            text "        graphData.nodes[id].streamState = 'unloaded';"
            text "    });"
            text "    if (graphData.nodes[playerActiveNodeId]) {"
            text "        graphData.nodes[playerActiveNodeId].streamState = 'active';"
            text "        const activeNode = graphData.nodes[playerActiveNodeId];"
            text "        const neighbors = [...activeNode.local_edges, ...activeNode.meta_edges];"
            text "        neighbors.forEach(nId => {"
            text "            if (graphData.nodes[nId]) {"
            text "                graphData.nodes[nId].streamState = 'loaded';"
            text "            }"
            text "        });"
            text "    }"
            text "    render2DTopologyMap();"
            text "    renderOutliner();"
            text "    drawViewport();"
            text "    renderDetailsPanel();"
            text "}"

            # Tab setups
            text "function setupTabs() {"
            text "    const tabBtnPlace = document.getElementById('tab-btn-place-actors');"
            text "    const tabBtnVars = document.getElementById('tab-btn-variables');"
            text "    const panePlace = document.getElementById('panel-place-actors');"
            text "    const paneVars = document.getElementById('panel-variables');"
            text "    tabBtnPlace.onclick = () => {"
            text "        tabBtnPlace.classList.add('panel-tab-active');"
            text "        tabBtnVars.classList.remove('panel-tab-active');"
            text "        panePlace.classList.add('tab-content-active');"
            text "        paneVars.classList.remove('tab-content-active');"
            text "    };"
            text "    tabBtnVars.onclick = () => {"
            text "        tabBtnVars.classList.add('panel-tab-active');"
            text "        tabBtnPlace.classList.remove('panel-tab-active');"
            text "        paneVars.classList.add('tab-content-active');"
            text "        panePlace.classList.remove('tab-content-active');"
            text "    };"
            text "    const tabBtn3d = document.getElementById('tab-btn-3d-viewport');"
            text "    const tabBtnBP = document.getElementById('tab-btn-blueprint-graph');"
            text "    const pane3d = document.getElementById('viewport-3d-pane');"
            text "    const paneBP = document.getElementById('viewport-blueprint-pane');"
            text "    tabBtn3d.onclick = () => {"
            text "        tabBtn3d.classList.add('viewport-tab-active');"
            text "        tabBtnBP.classList.remove('viewport-tab-active');"
            text "        pane3d.classList.add('viewport-container-active');"
            text "        paneBP.classList.remove('viewport-container-active');"
            text "        canvas3d.width = canvas3d.parentElement.clientWidth;"
            text "        canvas3d.height = canvas3d.parentElement.clientHeight;"
            text "        drawViewport();"
            text "    };"
            text "    tabBtnBP.onclick = () => {"
            text "        tabBtnBP.classList.add('viewport-tab-active');"
            text "        tabBtn3d.classList.remove('viewport-tab-active');"
            text "        paneBP.classList.add('viewport-container-active');"
            text "        pane3d.classList.remove('viewport-container-active');"
            text "        render2DTopologyMap();"
            text "    };"
            text "    const tabBtnDrawer = document.getElementById('tab-btn-content-drawer');"
            text "    const tabBtnLog = document.getElementById('tab-btn-output-log');"
            text "    const tabBtnOsc = document.getElementById('tab-btn-oscilloscope');"
            text "    const tabBtnChrono = document.getElementById('tab-btn-chrono-hnsw');"
            text "    const paneDrawer = document.getElementById('bottom-content-drawer');"
            text "    const paneLog = document.getElementById('bottom-output-log');"
            text "    const paneOsc = document.getElementById('bottom-oscilloscope');"
            text "    const paneChrono = document.getElementById('bottom-chrono-hnsw');"
            text "    const clearActive = () => {"
            text "        tabBtnDrawer.classList.remove('bottom-tab-active');"
            text "        tabBtnLog.classList.remove('bottom-tab-active');"
            text "        tabBtnOsc.classList.remove('bottom-tab-active');"
            text "        tabBtnChrono.classList.remove('bottom-tab-active');"
            text "        paneDrawer.classList.remove('bottom-tab-content-active');"
            text "        paneLog.classList.remove('bottom-tab-content-active');"
            text "        paneOsc.classList.remove('bottom-tab-content-active');"
            text "        paneChrono.classList.remove('bottom-tab-content-active');"
            text "    };"
            text "    tabBtnDrawer.onclick = () => { clearActive(); tabBtnDrawer.classList.add('bottom-tab-active'); paneDrawer.classList.add('bottom-tab-content-active'); };"
            text "    tabBtnLog.onclick = () => { clearActive(); tabBtnLog.classList.add('bottom-tab-active'); paneLog.classList.add('bottom-tab-content-active'); };"
            text "    tabBtnOsc.onclick = () => { clearActive(); tabBtnOsc.classList.add('bottom-tab-active'); paneOsc.classList.add('bottom-tab-content-active'); resizeOscilloscope(); };"
            text "    tabBtnChrono.onclick = () => { clearActive(); tabBtnChrono.classList.add('bottom-tab-active'); paneChrono.classList.add('bottom-tab-content-active'); updateTimelineLabel(); };"
            text "}"

            # Chrono-HNSW Timeline scrubber history
            text "function recordHistorySnapshot() {"
            text "    const snapshot = JSON.parse(JSON.stringify(graphData.nodes));"
            text "    chronoHistory.push({"
            text "        timestamp: new Date().toLocaleTimeString(),"
            text "        nodes: snapshot"
            text "    });"
            text "    const scrubber = document.getElementById('timeline-scrubber');"
            text "    if (scrubber) {"
            text "        scrubber.max = chronoHistory.length - 1;"
            text "        scrubber.value = chronoHistory.length - 1;"
            text "    }"
            text "    updateTimelineLabel();"
            text "}"
            text "function updateTimelineLabel() {"
            text "    const label = document.getElementById('timeline-status-label');"
            text "    const scrubber = document.getElementById('timeline-scrubber');"
            text "    if (label && scrubber) {"
            text "        if (chronoHistory.length === 0) {"
            text "            label.innerText = 'No ticks recorded. Strike nodes to record states.';"
            text "        } else {"
            text "            const cur = parseInt(scrubber.value) || 0;"
            text "            label.innerText = 'Showing Chrono Tick ' + (cur + 1) + ' of ' + chronoHistory.length + ' (' + chronoHistory[cur].timestamp + ')';"
            text "        }"
            text "    }"
            text "}"
            text "function loadHistoryState(idx) {"
            text "    if (idx >= 0 && idx < chronoHistory.length) {"
            text "        graphData.nodes = JSON.parse(JSON.stringify(chronoHistory[idx].nodes));"
            text "        drawViewport();"
            text "        updateTimelineLabel();"
            text "        if (selectedNodeId && graphData.nodes[selectedNodeId]) {"
            text "            renderDetailsPanel();"
            text "            updateOscilloscope();"
            text "        }"
            text "    }"
            text "}"
            text "document.getElementById('timeline-scrubber').oninput = (e) => {"
            text "    loadHistoryState(parseInt(e.target.value));"
            text "};"
            text "document.getElementById('btn-timeline-rewind').onclick = () => {"
            text "    const scrubber = document.getElementById('timeline-scrubber');"
            text "    if (scrubber) {"
            text "        scrubber.value = 0;"
            text "        loadHistoryState(0);"
            text "    }"
            text "};"
            text "document.getElementById('btn-timeline-pause').onclick = () => {"
            text "    isPlayingHistory = false;"
            text "    if (historyPlayInterval) clearInterval(historyPlayInterval);"
            text "    logToOutputConsole('[CHRONO] Timeline playback paused.');"
            text "};"
            text "document.getElementById('btn-timeline-play').onclick = () => {"
            text "    if (chronoHistory.length < 2) return;"
            text "    isPlayingHistory = true;"
            text "    if (historyPlayInterval) clearInterval(historyPlayInterval);"
            text "    logToOutputConsole('[CHRONO] Continuous timeline playback started.');"
            text "    historyPlayInterval = setInterval(() => {"
            text "        if (!isPlayingHistory) return;"
            text "        const scrubber = document.getElementById('timeline-scrubber');"
            text "        let cur = parseInt(scrubber.value) || 0;"
            text "        cur = (cur + 1) % chronoHistory.length;"
            text "        scrubber.value = cur;"
            text "        loadHistoryState(cur);"
            text "    }, 600);"
            text "};"
            text "document.getElementById('btn-timeline-clear').onclick = () => {"
            text "    chronoHistory = [];"
            text "    isPlayingHistory = false;"
            text "    if (historyPlayInterval) clearInterval(historyPlayInterval);"
            text "    const scrubber = document.getElementById('timeline-scrubber');"
            text "    scrubber.max = 0;"
            text "    scrubber.value = 0;"
            text "    logToOutputConsole('[CHRONO] Timeline history cleared.');"
            text "    loadGraphState();"
            text "};"

            # 3D Viewport Projection Renderer
            text "let cameraPos = { x: 0, y: 15, z: 35 };"
            text "function project(x, y, z) {"
            text "    const cx = canvas3d.width / 2;"
            text "    const cy = canvas3d.height / 2;"
            text "    let dx = x - cameraPos.x;"
            text "    let dy = y - cameraPos.y;"
            text "    let dz = z - cameraPos.z;"
            text "    let x1 = dx * Math.cos(angleY) - dz * Math.sin(angleY);"
            text "    let z1 = dx * Math.sin(angleY) + dz * Math.cos(angleY);"
            text "    let y2 = dy * Math.cos(angleX) - z1 * Math.sin(angleX);"
            text "    let z2 = dy * Math.sin(angleX) + z1 * Math.cos(angleX);"
            text "    const dist = 30;"
            text "    if (z2 < 0.1) return null; // Behind camera"
            text "    const scale = (dist / z2) * viewportZoom;"
            text "    return {"
            text "        x: cx + x1 * scale * 10,"
            text "        y: cy - y2 * scale * 10,"
            text "        scale: scale"
            text "    };"
            text "}"
            
            text "function triggerRipple(nodeId) {"
            text "    const node = graphData.nodes[nodeId];"
            text "    if (node) {"
            text "        activeRipples.push({"
            text "            nodeId: nodeId,"
            text "            radius: 0,"
            text "            maxRadius: 180,"
            text "            speed: 6,"
            text "            x: node.x, y: node.y, z: node.z"
            text "        });"
            text "    }"
            text "}"

            text "function drawViewport() {"
            text "    const ctx = canvas3d.getContext('2d');"
            text "    ctx.fillStyle = '#050508';"
            text "    ctx.fillRect(0, 0, canvas3d.width, canvas3d.height);"
            
            text "    const layers = ["
            text "        { name: 'SKY HIGHWAYS (Z=12)', z: 12, color: 'rgba(56, 189, 248, 0.04)', textColor: '#38bdf8' },"
            text "        { name: 'SURFACE PATHS (Z=0)', z: 0, color: 'rgba(16, 185, 129, 0.03)', textColor: '#10b981' },"
            text "        { name: 'DUNGEON LABYRINTH (Z=-12)', z: -12, color: 'rgba(168, 85, 247, 0.04)', textColor: '#a855f7' }"
            text "    ];"
            
            text "    layers.forEach(layer => {"
            text "        const labelProj = project(-18, 0, layer.z);"
            text "        if (labelProj) {"
            text "            ctx.fillStyle = layer.textColor;"
            text "            ctx.font = '600 0.65rem sans-serif';"
            text "            ctx.fillText(layer.name, labelProj.x, labelProj.y - 8);"
            text "        }"
            text "        ctx.beginPath();"
            text "        ctx.strokeStyle = layer.color;"
            text "        ctx.lineWidth = 1;"
            text "        let first = true;"
            text "        for (let a = 0; a <= Math.PI * 2 + 0.1; a += 0.1) {"
            text "            const radius = 16;"
            text "            const px = radius * Math.cos(a);"
            text "            const py = radius * Math.sin(a);"
            text "            const proj = project(px, py, layer.z);"
            text "            if (proj) {"
            text "                if (first) { ctx.moveTo(proj.x, proj.y); first = false; }"
            text "                else ctx.lineTo(proj.x, proj.y);"
            text "            }"
            text "        }"
            text "        ctx.stroke();"
            text "    });"

            # Draw Connections in 3D (Spatial displacement offset)
            text "    ctx.lineWidth = 1.5;"
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const p1 = project(node.x, node.y, node.z);"
            text "        if (!p1) return;"
            text "        node.local_edges.forEach(neighborId => {"
            text "            const neighbor = graphData.nodes[neighborId];"
            text "            if (neighbor) {"
            text "                const p2 = project(neighbor.x, neighbor.y, neighbor.z);"
            text "                if (!p2) return;"
            text "                ctx.beginPath();"
            text "                if (node.streamState === 'active' && neighbor.streamState === 'loaded') {"
            text "                    ctx.strokeStyle = 'rgba(16, 185, 129, 0.4)';"
            text "                } else {"
            text "                    ctx.strokeStyle = 'rgba(255, 255, 255, 0.08)';"
            text "                }"
            text "                ctx.moveTo(p1.x, p1.y);"
            text "                ctx.lineTo(p2.x, p2.y);"
            text "                ctx.stroke();"
            text "            }"
            text "        });"
            text "        node.meta_edges.forEach(neighborId => {"
            text "            const neighbor = graphData.nodes[neighborId];"
            text "            if (neighbor) {"
            text "                const p2 = project(neighbor.x, neighbor.y, neighbor.z);"
            text "                if (!p2) return;"
            text "                ctx.beginPath();"
            text "                ctx.strokeStyle = 'rgba(56, 189, 248, 0.3)';"
            text "                ctx.setLineDash([4, 4]);"
            text "                ctx.moveTo(p1.x, p1.y);"
            text "                ctx.lineTo(p2.x, p2.y);"
            text "                ctx.stroke();"
            text "                ctx.setLineDash([]);"
            text "            }"
            text "        });"
            text "    });"

            # Draw flowing photons (energy fields) along edges
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const p1 = project(node.x, node.y, node.z);"
            text "        if (!p1) return;"
            text "        node.local_edges.forEach(neighborId => {"
            text "            const neighbor = graphData.nodes[neighborId];"
            text "            if (neighbor) {"
            text "                const p2 = project(neighbor.x, neighbor.y, neighbor.z);"
            text "                if (!p2) return;"
            text "                const emEnergy = (node.resonance_vector ? node.resonance_vector[6] : 0.0) +"
            text "                                 (neighbor.resonance_vector ? neighbor.resonance_vector[6] : 0.0);"
            text "                const acEnergy = (node.resonance_vector ? node.resonance_vector[7] : 0.0) +"
            text "                                 (neighbor.resonance_vector ? neighbor.resonance_vector[7] : 0.0);"
            text "                if (emEnergy > 0.02 || acEnergy > 0.02) {"
            text "                    const totalEnergy = emEnergy + acEnergy;"
            text "                    const speed = 0.003 + totalEnergy * 0.005;"
            text "                    const progress = (Date.now() * speed) % 1.0;"
            text "                    const dotX = p1.x * (1 - progress) + p2.x * progress;"
            text "                    const dotY = p1.y * (1 - progress) + p2.y * progress;"
            text "                    ctx.beginPath();"
            text "                    ctx.fillStyle = emEnergy > acEnergy ? '#38bdf8' : '#e25c00';"
            text "                    ctx.arc(dotX, dotY, (2 + totalEnergy * 3) * p1.scale, 0, Math.PI * 2);"
            text "                    ctx.fill();"
            text "                }"
            text "            }"
            text "        });"
            text "    });"

            # Draw active shockwave ripples
            text "    activeRipples.forEach((ripple, index) => {"
            text "        ripple.radius += ripple.speed;"
            text "        const nodeProj = project(ripple.x, ripple.y, ripple.z);"
            text "        if (nodeProj) {"
            text "            ctx.beginPath();"
            text "            ctx.strokeStyle = 'rgba(226, 92, 0, ' + (1 - ripple.radius / ripple.maxRadius) + ')';"
            text "            ctx.lineWidth = 2;"
            text "            ctx.arc(nodeProj.x, nodeProj.y, ripple.radius * nodeProj.scale, 0, Math.PI * 2);"
            text "            ctx.stroke();"
            text "        }"
            text "        if (ripple.radius >= ripple.maxRadius) {"
            text "            activeRipples.splice(index, 1);"
            text "        }"
            text "    });"

            # Draw nodes (Spheres with size deforms, thermal glow, EM halos)
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const isSelected = nodeId === selectedNodeId;"
            text "        const isActive = nodeId === playerActiveNodeId;"
            text "        let dx = 0, dy = 0, dz = 0, acMod = 0.0, emMod = 0.0, thMod = 0.0, grMod = 0.0;"
            text "        if (node.resonance_vector) {"
            text "            acMod = node.resonance_vector[7];"
            text "            emMod = node.resonance_vector[6];"
            text "            thMod = node.resonance_vector[8];"
            text "            grMod = node.resonance_vector[9];"
            text "        }"
            text "        const proj = project(node.x, node.y, node.z);"
            text "        if (!proj) return;"
            text "        const sizePulse = Math.sin(Date.now() * 0.08) * acMod * 4.0;"
            text "        const baseSize = isSelected ? 12 : 7;"
            text "        const finalSize = Math.max(3, (baseSize + sizePulse) * proj.scale);"
            text "        let baseR = 16, baseG = 185, baseB = 129;"
            text "        if (node.layer === 'sky') { baseR = 56; baseG = 189; baseB = 248; }"
            text "        else if (node.layer === 'dungeon') { baseR = 168; baseG = 85; baseB = 247; }"
            text "        const thermalMix = Math.min(1.0, thMod * 1.5);"
            text "        const r = Math.floor(baseR * (1 - thermalMix) + 239 * thermalMix);"
            text "        const g = Math.floor(baseG * (1 - thermalMix) + 68 * thermalMix);"
            text "        const b = Math.floor(baseB * (1 - thermalMix) + 68 * thermalMix);"
            text "        if (emMod > 0.05) {"
            text "            ctx.beginPath();"
            text "            ctx.strokeStyle = 'rgba(56, 189, 248, ' + (emMod * 0.8) + ')';"
            text "            ctx.lineWidth = 1.5;"
            text "            ctx.arc(proj.x, proj.y, (baseSize + 6 + Math.sin(Date.now()*0.1)*3.0) * proj.scale, 0, Math.PI * 2);"
            text "            ctx.stroke();"
            text "        }"
            text "        if (grMod > 0.05) {"
            text "            ctx.beginPath();"
            text "            ctx.strokeStyle = 'rgba(255, 255, 255, ' + (grMod * 0.2) + ')';"
            text "            ctx.lineWidth = 0.5;"
            text "            ctx.arc(proj.x, proj.y, (baseSize + 12) * proj.scale, 0, Math.PI * 2);"
            text "            ctx.stroke();"
            text "        }"
            text "        ctx.beginPath();"
            text "        ctx.fillStyle = 'rgb(' + r + ',' + g + ',' + b + ')';"
            text "        ctx.arc(proj.x, proj.y, finalSize, 0, Math.PI * 2);"
            text "        ctx.fill();"
            text "        if (isSelected) {"
            text "            ctx.beginPath();"
            text "            ctx.strokeStyle = '#e25c00';"
            text "            ctx.lineWidth = 2;"
            text "            ctx.arc(proj.x, proj.y, finalSize + 3, 0, Math.PI * 2);"
            text "            ctx.stroke();"
            text "        }"
            text "        if (isActive) {"
            text "            ctx.beginPath();"
            text "            ctx.strokeStyle = '#10b981';"
            text "            ctx.lineWidth = 1.5;"
            text "            ctx.arc(proj.x, proj.y, finalSize + 6, 0, Math.PI * 2);"
            text "            ctx.stroke();"
            text "        }"
            text "        ctx.fillStyle = '#ffffff';"
            text "        ctx.font = '500 0.7rem sans-serif';"
            text "        ctx.fillText(nodeId, proj.x + 12, proj.y + 4);"
            text "    });"
            text "}"

            text "let isRightMouseDown = false;"
            text "canvas3d.oncontextmenu = (e) => { e.preventDefault(); };"
            text "canvas3d.onmousedown = (e) => {"
            text "    if (e.button === 2) {"
            text "        isRightMouseDown = true;"
            text "        return;"
            text "    }"
            text "    const rect = canvas3d.getBoundingClientRect();"
            text "    const clickX = e.clientX - rect.left;"
            text "    const clickY = e.clientY - rect.top;"
            text "    let clickedNode = null;"
            text "    let minD = 20;"
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const proj = project(node.x, node.y, node.z);"
            text "        if (proj) {"
            text "            const d = Math.hypot(clickX - proj.x, clickY - proj.y);"
            text "            if (d < minD) {"
            text "                minD = d;"
            text "                clickedNode = nodeId;"
            text "            }"
            text "        }"
            text "    });"
            text "    if (clickedNode) selectActor(clickedNode);"
            text "};"
            
            text "document.addEventListener('mousemove', (e) => {"
            text "    if (isRightMouseDown) {"
            text "        angleY += e.movementX * 0.002;"
            text "        angleX = Math.max(-Math.PI/2, Math.min(Math.PI/2, angleX + e.movementY * 0.002));"
            text "        drawViewport();"
            text "    }"
            text "});"
            text "document.addEventListener('mouseup', (e) => {"
            text "    if (e.button === 2) isRightMouseDown = false;"
            text "});"
            text "let keys = {};"
            text "document.addEventListener('keydown', (e) => { keys[e.key.toLowerCase()] = true; });"
            text "document.addEventListener('keyup', (e) => { keys[e.key.toLowerCase()] = false; });"
            text "function updateCamera() {"
            text "    const speed = 0.5;"
            text "    let dx = 0, dz = 0;"
            text "    if (keys['w']) dz -= speed;"
            text "    if (keys['s']) dz += speed;"
            text "    if (keys['a']) dx -= speed;"
            text "    if (keys['d']) dx += speed;"
            text "    if (dx !== 0 || dz !== 0) {"
            text "        let fx = Math.cos(angleY) * dx + Math.sin(angleY) * dz;"
            text "        let fz = -Math.sin(angleY) * dx + Math.cos(angleY) * dz;"
            text "        cameraPos.x += fx; cameraPos.z += fz;"
            text "        drawViewport();"
            text "    }"
            text "}"
            text "setInterval(updateCamera, 16);"
            text "canvas3d.onwheel = (e) => {"
            text "    e.preventDefault();"
            text "    if (e.deltaY < 0) viewportZoom = Math.min(3.0, viewportZoom * 1.1);"
            text "    else viewportZoom = Math.max(0.2, viewportZoom / 1.1);"
            text "    drawViewport();"
            text "};"
            text "document.getElementById('btn-reset-cam').onclick = () => {"
            text "    angleX = 0.5; angleY = 0.6; viewportZoom = 1.0; cameraPos = { x: 0, y: 15, z: 35 }; drawViewport();"
            text "};"

            # 2D Map Editor Grid Renderers
            text "function render2DTopologyMap() {"
            text "    const layer = document.getElementById('editor-nodes-layer');"
            text "    if (!layer) return;"
            text "    layer.innerHTML = '';"
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const block = document.createElement('div');"
            text "        block.className = 'node-block';"
            text "        block.id = 'node2d_' + nodeId;"
            
            # Position coordinates translation (multiply by 20 for scaling)
            text "        const screenX = node.x * 20 + 200;"
            text "        const screenY = node.y * 20 + 200;"
            text "        block.style.transform = 'translate(' + screenX + 'px, ' + screenY + 'px)';"
            
            # Streaming indicator colors
            text "        let statusLabel = '';"
            text "        if (node.streamState === 'active') {"
            text "            block.style.borderColor = '#e25c00';"
            text "            statusLabel = ' <span style=\"color: #e25c00; font-weight: 800; font-size: 0.65rem;\">[ACTIVE]</span>';"
            text "        } else if (node.streamState === 'loaded') {"
            text "            block.style.borderColor = '#10b981';"
            text "            statusLabel = ' <span style=\"color: #10b981; font-size: 0.65rem;\">[LOADED]</span>';"
            text "        } else {"
            text "            block.style.borderColor = '#27272a';"
            text "            block.style.opacity = '0.55';"
            text "        }"
            
            text "        if (nodeId === selectedNodeId) {"
            text "            block.style.boxShadow = '0px 0px 0px 2px #e25c00';"
            text "        }"
            
            text "        block.onclick = (e) => {"
            text "            e.stopPropagation();"
            text "            selectActor(nodeId);"
            text "        };"
            
            # Header
            text "        const header = document.createElement('div');"
            text "        header.className = 'node-header';"
            text "        let lColor = '#10b981';"
            text "        if (node.layer === 'sky') lColor = '#38bdf8';"
            text "        else if (node.layer === 'dungeon') lColor = '#a855f7';"
            text "        header.style.backgroundColor = lColor + '22';"
            text "        header.innerHTML = nodeId + statusLabel;"
            text "        header.onmousedown = (e) => startNodeDrag(e, nodeId);"
            text "        block.appendChild(header);"
            
            # Body displaying internal room entities
            text "        const body = document.createElement('div');"
            text "        body.className = 'node-body flex-col-start';"
            text "        const entTitle = document.createElement('div');"
            text "        entTitle.className = 'panel-section-title';"
            text "        entTitle.innerText = 'ENTITIES';"
            text "        body.appendChild(entTitle);"
            text "        const list = document.createElement('div');"
            text "        list.style.fontSize = '0.65rem';"
            text "        list.style.color = '#cbd5e1';"
            text "        const entities = node.entities || [];"
            text "        if (entities.length === 0) {"
            text "            list.innerHTML = '<span style=\"color: #71717a;\">Empty room</span>';"
            text "        } else {"
            text "            list.innerHTML = entities.map(ent => '• ' + ent).join('<br/>');"
            text "        }"
            text "        body.appendChild(list);"
            text "        block.appendChild(body);"
            text "        layer.appendChild(block);"
            text "    });"
            text "    draw2DConnections();"
            text "}"

            # Draw SVG connections in 2D grid editor
            text "function draw2DConnections() {"
            text "    const svg = document.getElementById('editor-connections-layer');"
            text "    if (!svg) return;"
            text "    svg.innerHTML = '';"
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        const sX1 = node.x * 20 + 200 + 100;"
            text "        const sY1 = node.y * 20 + 200 + 30;"
            text "        node.local_edges.forEach(neighborId => {"
            text "            const neighbor = graphData.nodes[neighborId];"
            text "            if (neighbor) {"
            text "                const sX2 = neighbor.x * 20 + 200 + 100;"
            text "                const sY2 = neighbor.y * 20 + 200 + 30;"
            text "                draw2DCurve(sX1, sY1, sX2, sY2, 'rgba(255, 255, 255, 0.12)', false);"
            text "            }"
            text "        });"
            text "        node.meta_edges.forEach(neighborId => {"
            text "            const neighbor = graphData.nodes[neighborId];"
            text "            if (neighbor) {"
            text "                const sX2 = neighbor.x * 20 + 200 + 100;"
            text "                const sY2 = neighbor.y * 20 + 200 + 30;"
            text "                draw2DCurve(sX1, sY1, sX2, sY2, 'rgba(56, 189, 248, 0.35)', true);"
            text "            }"
            text "        });"
            text "    });"
            text "}"
            
            text "function draw2DCurve(x1, y1, x2, y2, color, isDashed) {"
            text "    const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');"
            text "    const dx = Math.abs(x2 - x1) * 0.4;"
            text "    const d = 'M ' + x1 + ' ' + y1 + ' C ' + (x1 + dx) + ' ' + y1 + ', ' + (x2 - dx) + ' ' + y2 + ', ' + x2 + ' ' + y2;"
            text "    path.setAttribute('d', d);"
            text "    path.setAttribute('stroke', color);"
            text "    path.setAttribute('stroke-width', '1.5');"
            text "    path.setAttribute('fill', 'none');"
            text "    if (isDashed) {"
            text "        path.setAttribute('stroke-dasharray', '4 4');"
            text "    }"
            text "    svgLayer.appendChild(path);"
            text "}"

            # 2D Grid node dragging
            text "function startNodeDrag(e, id) {"
            text "    e.stopPropagation();"
            text "    dragNode = id;"
            text "    const node = graphData.nodes[id];"
            text "    dragOffset.x = e.clientX - (node.x * 20);"
            text "    dragOffset.y = e.clientY - (node.y * 20);"
            text "    document.onmousemove = dragNodeMove;"
            text "    document.onmouseup = stopNodeDrag;"
            text "}"
            text "function dragNodeMove(e) {"
            text "    if (!dragNode) return;"
            text "    const node = graphData.nodes[dragNode];"
            text "    node.x = (e.clientX - dragOffset.x) / 20.0;"
            text "    node.y = (e.clientY - dragOffset.y) / 20.0;"
            text "    node.x = Math.max(-25.0, Math.min(25.0, node.x));"
            text "    node.y = Math.max(-25.0, Math.min(25.0, node.y));"
            text "    render2DTopologyMap();"
            text "    drawViewport();"
            text "}"
            text "function stopNodeDrag() {"
            text "    if (dragNode) {"
            text "        const node = graphData.nodes[dragNode];"
            
            # Persist coordinate updates back to server
            text "        fetch('/api/update_node', {"
            text "            method: 'POST',"
            text "            headers: { 'Content-Type': 'application/json' },"
            text "            body: JSON.stringify({"
            text "                node_id: dragNode,"
            text "                x: node.x,"
            text "                y: node.y,"
            text "                z: node.z"
            text "            })"
            text "        });"
            text "    }"
            text "    dragNode = null;"
            text "    document.onmousemove = null;"
            text "    document.onmouseup = null;"
            text "}"

            # World partition outliner renderer
            text "function renderOutliner() {"
            text "    const outliner = document.getElementById('world-outliner');"
            text "    if (!outliner) return;"
            text "    outliner.innerHTML = '';"
            text "    const layers = ['sky', 'surface', 'dungeon'];"
            text "    layers.forEach(layer => {"
            text "        const header = document.createElement('div');"
            text "        header.className = 'panel-section-title';"
            text "        header.innerText = layer.toUpperCase() + ' LAYER';"
            text "        outliner.appendChild(header);"
            text "        Object.keys(graphData.nodes).forEach(nodeId => {"
            text "            const node = graphData.nodes[nodeId];"
            text "            if (node.layer === layer) {"
            text "                const item = document.createElement('div');"
            text "                item.className = 'outliner-item' + (nodeId === selectedNodeId ? ' outliner-item-selected' : '');"
            text "                item.innerHTML = '<span>● ' + nodeId + '</span><span class=\"outliner-type\">' + node.material_id + '</span>';"
            text "                item.onclick = () => selectActor(nodeId);"
            text "                outliner.appendChild(item);"
            text "            }"
            text "        });"
            text "    });"
            text "}"

            # Strike & physical updates
            text "function selectActor(nodeId) {"
            text "    selectedNodeId = nodeId;"
            text "    selectedBlueprintNodeId = null;"
            text "    renderOutliner();"
            text "    drawViewport();"
            text "    render2DTopologyMap();"
            text "    renderDetailsPanel();"
            text "}"

            text "function triggerPhysicalStrike(nodeId) {"
            text "    logToOutputConsole('[ACTOR] Strike command dispatched to Actor: ' + nodeId);"
            text "    fetch('/api/trigger', {"
            text "        method: 'POST',"
            text "        headers: { 'Content-Type': 'application/json' },"
            text "        body: JSON.stringify({ node_id: nodeId })"
            text "    })"
            text "    .then(r => r.json())"
            text "    .then(data => {"
            text "        logToOutputConsole('[PHYSICS] Spike feedback received. Peak Match: ' + (data.peak_hit ? '💥 TRUE' : 'FALSE'));"
            text "        if (data.peak_hit) {"
            text "            logToOutputConsole('[COMPILER] Resonator matching matrix: ' + data.material_id, 'warn');"
            text "        }"
            text "        Object.keys(data.graph.nodes).forEach(id => {"
            text "            if (graphData.nodes[id]) {"
            text "                graphData.nodes[id].resonance_vector = data.graph.nodes[id].resonance_vector;"
            text "            }"
            text "        });"
            text "        triggerRipple(nodeId);"
            text "        recordHistorySnapshot();"
            text "        drawViewport();"
            text "        updateOscilloscope();"
            text "    })"
            text "    .catch(err => {"
            text "        logToOutputConsole('[ERROR] Strike command failed: ' + err.message, 'err');"
            text "    });"
            text "}"

            # Dynamic Details panel properties editor
            text "function renderDetailsPanel() {"
            text "    const details = document.getElementById('selected-actor-details');"
            text "    if (!details) return;"
            text "    if (selectedNodeId) {"
            text "        const node = graphData.nodes[selectedNodeId];"
            text "        if (!node) {"
            text "            details.innerHTML = '<div class=\"empty-details-text\">Select an Actor to view details</div>';"
            text "            return;"
            text "        }"
            text "        let html = '';"
            
            # Transform Location
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">Transform</div>';"
            text "        html += '  <div class=\"details-row\">';"
            text "        html += '    <span class=\"details-label\">Location</span>';"
            text "        html += '    <div class=\"details-coord-row\">';"
            text "        html += '      <div class=\"coord-input-container\">';"
            text "        html += '        <span class=\"coord-label coord-label-x\">X</span>';"
            text "        html += '        <input class=\"coord-input\" type=\"number\" id=\"detail-pos-x\" value=\"' + node.x.toFixed(1) + '\" step=\"0.5\"/>';"
            text "        html += '      </div>';"
            text "        html += '      <div class=\"coord-input-container\">';"
            text "        html += '        <span class=\"coord-label coord-label-y\">Y</span>';"
            text "        html += '        <input class=\"coord-input\" type=\"number\" id=\"detail-pos-y\" value=\"' + node.y.toFixed(1) + '\" step=\"0.5\"/>';"
            text "        html += '      </div>';"
            text "        html += '      <div class=\"coord-input-container\">';"
            text "        html += '        <span class=\"coord-label coord-label-z\">Z</span>';"
            text "        html += '        <input class=\"coord-input\" type=\"number\" id=\"detail-pos-z\" value=\"' + node.z.toFixed(1) + '\" step=\"0.5\"/>';"
            text "        html += '      </div>';"
            text "        html += '    </div>';"
            text "        html += '  </div>';"
            text "        html += '</div>';"

            # Level Streaming controls
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">Level Streaming State</div>';"
            text "        html += '  <div class=\"details-row\">';"
            text "        html += '    <span class=\"details-label\">Stream State</span>';"
            text "        html += '    <span style=\"font-size: 0.75rem; font-weight: 700; color: ' + (node.streamState==='active'?'#e25c00':node.streamState==='loaded'?'#10b981':'#71717a') + ';\">' + node.streamState.toUpperCase() + '</span>';"
            text "        html += '  </div>';"
            text "        html += '  <button class=\"action-btn\" id=\"btn-teleport-player\" style=\"width: 100%; margin-top: 6px;\">📍 Teleport Player Here</button>';"
            text "        html += '</div>';"

            # Spawning / Entities container
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">Entities Inside Room</div>';"
            text "        html += '  <div class=\"variables-list\">';"
            text "        const entities = node.entities || [];"
            text "        entities.forEach((ent, eIdx) => {"
            text "            html += '    <div class=\"var-item\" style=\"justify-content: space-between;\">';"
            text "            html += '      <span style=\"font-size: 0.72rem; color: #fff;\">⚙ ' + ent + '</span>';"
            text "            html += '      <button class=\"action-btn\" onclick=\"removeEntity(\\'' + selectedNodeId + '\\',' + eIdx + ')\" style=\"padding: 2px 6px; background: rgba(239,68,68,0.1); border-color: rgba(239,68,68,0.25);\">x</button>';"
            text "            html += '    </div>';"
            text "        });"
            text "        html += '  </div>';"
            text "        html += '  <div class=\"details-row\" style=\"margin-top: 6px; gap: 4px;\">';"
            text "        html += '    <input class=\"details-value-input\" type=\"text\" id=\"input-new-entity\" placeholder=\"Entity template...\" style=\"width: 100%;\"/>';"
            text "        html += '    <button class=\"action-btn\" id=\"btn-add-entity\">Add</button>';"
            text "        html += '  </div>';"
            text "        html += '</div>';"

            # Material Select
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">Acoustic Material</div>';"
            text "        html += '  <div class=\"details-row\">';"
            text "        html += '    <span class=\"details-label\">Material ID</span>';"
            text "        html += '    <select class=\"var-type-select\" id=\"detail-material\" style=\"width: 140px;\">';"
            text "        html += '      <option value=\"chrome\"' + (node.material_id === 'chrome' ? ' selected' : '') + '>Chrome (High tension)</option>';"
            text "        html += '      <option value=\"steel\"' + (node.material_id === 'steel' ? ' selected' : '') + '>Steel (Medium tension)</option>';"
            text "        html += '      <option value=\"wood\"' + (node.material_id === 'wood' ? ' selected' : '') + '>Wood (Low tension)</option>';"
            text "        html += '    </select>';"
            text "        html += '  </div>';"
            text "        html += '</div>';"

            # Edge connector dropdowns
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">Link Pathways</div>';"
            text "        html += '  <div class=\"details-row\" style=\"gap: 4px;\">';"
            text "        html += '    <select class=\"var-type-select\" id=\"select-link-target\" style=\"flex: 1;\">';"
            text "        Object.keys(graphData.nodes).forEach(otherId => {"
            text "            if (otherId !== selectedNodeId) {"
            text "                html += '      <option value=\"' + otherId + '\">' + otherId + '</option>';"
            text "            }"
            text "        });"
            text "        html += '    </select>';"
            text "        html += '    <select class=\"var-type-select\" id=\"select-link-type\" style=\"width: 80px;\">';"
            text "        html += '      <option value=\"local\">Local</option>';"
            text "        html += '      <option value=\"meta\">Meta</option>';"
            text "        html += '    </select>';"
            text "        html += '    <button class=\"action-btn\" id=\"btn-create-pathway\">Link</button>';"
            text "        html += '  </div>';"
            text "        html += '</div>';"

            # Resonance sliders
            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <div class=\"panel-section-title\">12-String Resonance Profiles</div>';"
            text "        html += '  <div class=\"details-label\">Tension Vector</div>';"
            text "        html += '  <div class=\"resonance-sliders-grid\">';"
            text "        for (let i = 0; i < 12; i++) {"
            text "            html += '    <div class=\"slider-item\">';"
            text "            html += '      <span class=\"slider-index\">S' + i + '</span>';"
            text "            html += '      <input class=\"slider-val-input\" type=\"number\" id=\"tension-' + i + '\" value=\"' + node.tension[i].toFixed(2) + '\" step=\"0.05\" min=\"0\" max=\"3\"/>';"
            text "            html += '    </div>';"
            text "        }"
            text "        html += '  </div>';"
            text "        html += '  <div class=\"details-label\" style=\"margin-top: 8px;\">Gauge Vector</div>';"
            text "        html += '  <div class=\"resonance-sliders-grid\">';"
            text "        for (let i = 0; i < 12; i++) {"
            text "            html += '    <div class=\"slider-item\">';"
            text "            html += '      <span class=\"slider-index\">S' + i + '</span>';"
            text "            html += '      <input class=\"slider-val-input\" type=\"number\" id=\"gauge-' + i + '\" value=\"' + node.gauge[i].toFixed(2) + '\" step=\"0.05\" min=\"0\" max=\"3\"/>';"
            text "            html += '    </div>';"
            text "        }"
            text "        html += '  </div>';"
            text "        html += '</div>';"

            text "        html += '<div class=\"details-section\">';"
            text "        html += '  <button class=\"play-btn\" id=\"btn-strike-actor\" style=\"width: 100%; text-align: center; justify-content: center; display: flex; padding: 8px;\">⚡ Strike Resonance Wave</button>';"
            text "        html += '</div>';"
            
            text "        details.innerHTML = html;"
            
            # Hook up updates
            text "        const updateActorProps = () => {"
            text "            node.x = parseFloat(document.getElementById('detail-pos-x').value) || 0;"
            text "            node.y = parseFloat(document.getElementById('detail-pos-y').value) || 0;"
            text "            node.z = parseFloat(document.getElementById('detail-pos-z').value) || 0;"
            text "            node.material_id = document.getElementById('detail-material').value;"
            text "            for (let i = 0; i < 12; i++) {"
            text "                node.tension[i] = parseFloat(document.getElementById('tension-' + i).value) || 0.0;"
            text "                node.gauge[i] = parseFloat(document.getElementById('gauge-' + i).value) || 0.0;"
            text "            }"
            text "            drawViewport();"
            text "            render2DTopologyMap();"
            text "            fetch('/api/update_node', {"
            text "                method: 'POST',"
            text "                headers: { 'Content-Type': 'application/json' },"
            text "                body: JSON.stringify({"
            text "                    node_id: selectedNodeId,"
            text "                    x: node.x, y: node.y, z: node.z,"
            text "                    material_id: node.material_id,"
            text "                    tension: node.tension,"
            text "                    gauge: node.gauge"
            text "                })"
            text "            });"
            text "        };"
            
            text "        document.getElementById('detail-pos-x').onchange = updateActorProps;"
            text "        document.getElementById('detail-pos-y').onchange = updateActorProps;"
            text "        document.getElementById('detail-pos-z').onchange = updateActorProps;"
            text "        document.getElementById('detail-material').onchange = updateActorProps;"
            text "        for (let i = 0; i < 12; i++) {"
            text "            document.getElementById('tension-' + i).onchange = updateActorProps;"
            text "            document.getElementById('gauge-' + i).onchange = updateActorProps;"
            text "        }"
            
            # Teleport Player Here click handler
            text "        document.getElementById('btn-teleport-player').onclick = () => {"
            text "            playerActiveNodeId = selectedNodeId;"
            text "            logToOutputConsole('[STREAMING] Teleported Active Character to Node: ' + playerActiveNodeId);"
            text "            updateLevelStreaming();"
            text "        };"
            
            # Add Entity click handler
            text "        document.getElementById('btn-add-entity').onclick = () => {"
            text "            const entVal = document.getElementById('input-new-entity').value.trim();"
            text "            if (entVal) {"
            text "                if (!node.entities) node.entities = [];"
            text "                node.entities.push(entVal);"
            text "                logToOutputConsole('[ACTOR] Spawned entity \"' + entVal + '\" inside room ' + selectedNodeId);"
            text "                fetch('/api/update_node', {"
            text "                    method: 'POST',"
            text "                    headers: { 'Content-Type': 'application/json' },"
            text "                    body: JSON.stringify({ node_id: selectedNodeId, entities: node.entities })"
            text "                }).then(() => updateLevelStreaming());"
            text "            }"
            text "        };"

            # Pathway Link button click handler
            text "        document.getElementById('btn-create-pathway').onclick = () => {"
            text "            const targetId = document.getElementById('select-link-target').value;"
            text "            const linkType = document.getElementById('select-link-type').value;"
            text "            if (targetId) {"
            text "                if (linkType === 'meta') {"
            text "                    if (!node.meta_edges.includes(targetId)) node.meta_edges.push(targetId);"
            text "                    logToOutputConsole('[TOPOLOGY] Created global META pathway: ' + selectedNodeId + ' ↔ ' + targetId);"
            text "                    fetch('/api/update_node', {"
            text "                        method: 'POST',"
            text "                        headers: { 'Content-Type': 'application/json' },"
            text "                        body: JSON.stringify({ node_id: selectedNodeId, meta_edges: node.meta_edges })"
            text "                    }).then(() => updateLevelStreaming());"
            text "                } else {"
            text "                    if (!node.local_edges.includes(targetId)) node.local_edges.push(targetId);"
            text "                    logToOutputConsole('[TOPOLOGY] Created local spatial pathway: ' + selectedNodeId + ' ↔ ' + targetId);"
            text "                    fetch('/api/update_node', {"
            text "                        method: 'POST',"
            text "                        headers: { 'Content-Type': 'application/json' },"
            text "                        body: JSON.stringify({ node_id: selectedNodeId, local_edges: node.local_edges })"
            text "                    }).then(() => updateLevelStreaming());"
            text "                }"
            text "            }"
            text "        };"
            
            text "        document.getElementById('btn-strike-actor').onclick = () => triggerPhysicalStrike(selectedNodeId);"
            text "    } else {"
            text "        details.innerHTML = '<div class=\"empty-details-text\">Select an Actor to view details</div>';"
            text "    }"
            text "}"

            # Globally remove entity helper
            text "window.removeEntity = function(nodeId, entIdx) {"
            text "    const node = graphData.nodes[nodeId];"
            text "    if (node && node.entities) {"
            text "        const removed = node.entities.splice(entIdx, 1);"
            text "        logToOutputConsole('[ACTOR] Destroyed entity \"' + removed + '\" in room ' + nodeId);"
            text "        fetch('/api/update_node', {"
            text "            method: 'POST',"
            text "            headers: { 'Content-Type': 'application/json' },"
            text "            body: JSON.stringify({ node_id: nodeId, entities: node.entities })"
            text "        }).then(() => updateLevelStreaming());"
            text "    }"
            text "};"

            # Spawning new nodes onto the level layout topological index
            text "function setupPlaceActors() {"
            text "    document.querySelectorAll('.actor-item').forEach(el => {"
            text "        el.onclick = () => {"
            text "            const type = el.classList.contains('type-sky') ? 'sky' : el.classList.contains('type-surface') ? 'surface' : 'dungeon';"
            text "            const mat = el.classList.contains('material-chrome') ? 'chrome' : el.classList.contains('material-steel') ? 'steel' : 'wood';"
            text "            let prefix = type === 'sky' ? 'sky_new_' : type === 'surface' ? 'surf_new_' : 'dung_new_';"
            text "            let index = 0;"
            text "            while (graphData.nodes[prefix + index]) index++;"
            text "            const nodeId = prefix + index;"
            text "            const zVal = type === 'sky' ? 12.0 : type === 'surface' ? 0.0 : -12.0;"
            
            text "            graphData.nodes[nodeId] = {"
            text "                x: (Math.random() - 0.5) * 15.0,"
            text "                y: (Math.random() - 0.5) * 15.0,"
            text "                z: zVal,"
            text "                layer: type,"
            text "                material_id: mat,"
            text "                local_edges: [],"
            text "                meta_edges: [],"
            text "                resonance_vector: [0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1],"
            text "                tension: [1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0],"
            text "                gauge: [0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8],"
            text "                entities: ['StaticMesh:Floor']"
            text "            };"
            
            text "            logToOutputConsole('[ACTOR] Spawned new structural chamber ' + nodeId + ' on layer ' + type.toUpperCase());"
            
            # Post new node payload to server
            text "            fetch('/api/update_node', {"
            text "                method: 'POST',"
            text "                headers: { 'Content-Type': 'application/json' },"
            text "                body: JSON.stringify({"
            text "                    node_id: nodeId,"
            text "                    x: graphData.nodes[nodeId].x,"
            text "                    y: graphData.nodes[nodeId].y,"
            text "                    z: graphData.nodes[nodeId].z,"
            text "                    layer: graphData.nodes[nodeId].layer,"
            text "                    material_id: graphData.nodes[nodeId].material_id,"
            text "                    tension: graphData.nodes[nodeId].tension,"
            text "                    gauge: graphData.nodes[nodeId].gauge,"
            text "                    entities: graphData.nodes[nodeId].entities"
            text "                })"
            text "            }).then(() => updateLevelStreaming());"
            
            text "            selectActor(nodeId);"
            text "        };"
            text "    });"
            text "}"

            # Blueprint editor dummy callbacks (Backward compatibility)
            text "function addVariable() {"
            text "    const name = 'NewVar_' + varCounter++;"
            text "    variables[name] = { name: name, type: 'float', value: '1.0' };"
            text "    renderVariables();"
            text "}"
            text "function renderVariables() {"
            text "    varsContainer.innerHTML = '';"
            text "    Object.keys(variables).forEach(name => {"
            text "        const v = variables[name];"
            text "        const div = document.createElement('div');"
            text "        div.className = 'var-item';"
            text "        div.innerHTML = '<span class=\"var-indicator ' + v.type + '\"></span>' +"
            text "            '<input class=\"var-name-input\" value=\"' + v.name + '\" onchange=\"updateVarName(\\'' + name + '\\', this.value)\"/>';"
            text "        varsContainer.appendChild(div);"
            text "    });"
            text "}"
            text "window.updateVarName = function(oldName, newName) {"
            text "    if (variables[oldName] && oldName !== newName) {"
            text "        variables[newName] = variables[oldName];"
            text "        variables[newName].name = newName;"
            text "        delete variables[oldName];"
            text "        renderVariables();"
            text "    }"
            text "};"
            text "window.updateVarType = function(name, newType) {"
            text "    if (variables[name]) {"
            text "        variables[name].type = newType;"
            text "        renderVariables();"
            text "    }"
            text "};"
            
            text "function compileBlueprint() {"
            text "    logToOutputConsole('[COMPILER] Script compilation bypass: active topology map serves as compiled layout.');"
            text "}"

            # Oscilloscope frames
            text "function resizeOscilloscope() {"
            text "    oscCanvas = document.getElementById('oscilloscope');"
            text "    if (oscCanvas) {"
            text "        oscCanvas.width = oscCanvas.parentElement.clientWidth;"
            text "        oscCanvas.height = oscCanvas.parentElement.clientHeight;"
            text "        drawOscilloscopeFrame();"
            text "    }"
            text "}"
            text "function drawOscilloscopeFrame() {"
            text "    if (!oscCanvas) return;"
            text "    oscCtx = oscCanvas.getContext('2d');"
            text "    oscCtx.fillStyle = '#060608';"
            text "    oscCtx.fillRect(0, 0, oscCanvas.width, oscCanvas.height);"
            text "    oscCtx.strokeStyle = 'rgba(56, 189, 248, 0.04)';"
            text "    oscCtx.lineWidth = 1;"
            text "    const gridSize = 30;"
            text "    for (let x = 0; x < oscCanvas.width; x += gridSize) {"
            text "        oscCtx.beginPath();"
            text "        oscCtx.moveTo(x, 0);"
            text "        oscCtx.lineTo(x, oscCanvas.height);"
            text "        oscCtx.stroke();"
            text "    }"
            text "    for (let y = 0; y < oscCanvas.height; y += gridSize) {"
            text "        oscCtx.beginPath();"
            text "        oscCtx.moveTo(0, y);"
            text "        oscCtx.lineTo(oscCanvas.width, y);"
            text "        oscCtx.stroke();"
            text "    }"
            text "    oscCtx.strokeStyle = 'rgba(56, 189, 248, 0.15)';"
            text "    oscCtx.beginPath();"
            text "    oscCtx.moveTo(oscCanvas.width / 2, 0);"
            text "    oscCtx.lineTo(oscCanvas.width / 2, oscCanvas.height);"
            text "    oscCtx.moveTo(0, oscCanvas.height / 2);"
            text "    oscCtx.lineTo(oscCanvas.width, oscCanvas.height / 2);"
            text "    oscCtx.stroke();"
            text "}"
            text "function updateOscilloscope() {"
            text "    if (!oscCanvas) return;"
            text "    drawOscilloscopeFrame();"
            text "    const node = selectedNodeId ? graphData.nodes[selectedNodeId] : null;"
            text "    const resVector = (node && node.resonance_vector) ? node.resonance_vector : [0.1, 0.2, 0.15, 0.3, 0.4, 0.2, 0.8, 0.95, 0.5, 0.2, 0.1, 0.15];"
            text "    oscCtx.strokeStyle = '#e25c00';"
            text "    oscCtx.lineWidth = 2.5;"
            text "    oscCtx.beginPath();"
            text "    const count = 120;"
            text "    const step = oscCanvas.width / count;"
            text "    for (let i = 0; i < count; i++) {"
            text "        const t = (i / count) * 12.0;"
            text "        const baseIdx = Math.floor(t) % 12;"
            text "        const nextIdx = (baseIdx + 1) % 12;"
            text "        const frac = t - Math.floor(t);"
            text "        const resVal = resVector[baseIdx] * (1.0 - frac) + resVector[nextIdx] * frac;"
            text "        const angle = (i / count) * Math.PI * 8.0;"
            text "        const wave = Math.sin(angle) * resVal * (oscCanvas.height * 0.35);"
            text "        const x = i * step;"
            text "        const y = oscCanvas.height / 2 + wave;"
            text "        if (i === 0) oscCtx.moveTo(x, y);"
            text "        else oscCtx.lineTo(x, y);"
            text "    }"
            text "    oscCtx.stroke();"
            text "}"

            # Initialization and loop
            text "setupTabs();"
            text "loadGraphState();"
            text "setupPlaceActors();"
            text "window.addEventListener('resize', () => {"
            text "    canvas3d.width = canvas3d.parentElement.clientWidth;"
            text "    canvas3d.height = canvas3d.parentElement.clientHeight;"
            text "    drawViewport();"
            text "    resizeOscilloscope();"
            text "});"
            
            # Continuous physics wave decay + vibration rendering loop
            text "function animate(timestamp) {"
            text "    if (!isDraggingViewport) {"
            text "        angleY += 0.0015;"
            text "    }"
            text "    Object.keys(graphData.nodes).forEach(nodeId => {"
            text "        const node = graphData.nodes[nodeId];"
            text "        if (node.resonance_vector) {"
            text "            for (let i = 0; i < 12; i++) {"
            text "                const gaugeVal = node.gauge ? node.gauge[i] : 0.8;"
            text "                const decayRate = 0.96 + (gaugeVal * 0.012);"
            text "                node.resonance_vector[i] *= Math.min(0.992, decayRate);"
            text "                if (node.resonance_vector[i] < 0.01) {"
            text "                    node.resonance_vector[i] = 0.01;"
            text "                }"
            text "            }"
            text "        }"
            text "    });"
            text "    drawViewport();"
            text "    requestAnimationFrame(animate);"
            text "}"
            
            text "setTimeout(() => {"
            text "    canvas3d.width = canvas3d.parentElement.clientWidth;"
            text "    canvas3d.height = canvas3d.parentElement.clientHeight;"
            text "    drawViewport();"
            text "    requestAnimationFrame(animate);"
            text "}, 300);"
        endnode
    endnode

    # Style Rules - strictly checked by webdsl.py
    style .ue5-container
        display: flex
        flex-direction: column
        width: 100%
        height: 100%
        background-color: #0c0c0e
        color: #e2e8f0
        font-family: sans-serif
    endstyle

    style .ue5-header
        display: flex
        align-items: center
        justify-content: space-between
        height: 48px
        background-color: #151518
        padding-left: 12px
        padding-right: 12px
        z-index: 100
    endstyle

    style .header-left
        display: flex
        align-items: center
        gap: 16px
    endstyle

    style .project-title
        font-weight: 800
        font-size: 0.85rem
        color: #e25c00
        letter-spacing: 1px
    endstyle

    style .menu-item-text
        font-size: 0.78rem
        color: #a1a1aa
        cursor: pointer
    endstyle

    style .header-center
        display: flex
        gap: 4px
    endstyle

    style .mode-btn
        background-color: #27272a
        border: 1px
        border-style: solid
        border-color: #3f3f46
        color: #e4e4e7
        padding: 4px 12px
        border-radius: 4px
        font-size: 0.78rem
        cursor: pointer
    endstyle

    style .mode-btn-active
        background-color: #e25c00
        border: 1px
        border-style: solid
        border-color: #ff7300
        color: #ffffff
    endstyle

    style .header-right
        display: flex
        gap: 8px
    endstyle

    style .play-btn
        background-color: #166534
        border: 1px
        border-style: solid
        border-color: #15803d
        color: #ffffff
        padding: 6px 12px
        border-radius: 4px
        font-size: 0.78rem
        font-weight: 700
        cursor: pointer
    endstyle

    style .stop-btn
        background-color: #991b1b
        border: 1px
        border-style: solid
        border-color: #b91c1c
        color: #ffffff
        padding: 6px 12px
        border-radius: 4px
        font-size: 0.78rem
        font-weight: 700
        cursor: pointer
    endstyle

    style .h-divider
        height: 1px
        background-color: #27272a
        width: 100%
    endstyle

    style .v-divider
        width: 1px
        background-color: #27272a
        height: 100%
    endstyle

    style .ue5-workspace
        display: flex
        flex: 1
        height: 480px
        background-color: #09090b
    endstyle

    style .left-panel
        display: flex
        flex-direction: column
        width: 260px
        background-color: #121214
    endstyle

    style .tab-header-row
        display: flex
        background-color: #18181b
    endstyle

    style .panel-tab
        flex: 1
        background: transparent
        border: none
        color: #a1a1aa
        padding: 8px
        font-size: 0.75rem
        font-weight: 600
        cursor: pointer
        text-align: center
    endstyle

    style .panel-tab-active
        background-color: #121214
        color: #ffffff
    endstyle

    style .tab-content
        display: none
        flex-direction: column
        padding: 12px
        gap: 12px
        overflow: auto
    endstyle

    style .tab-content-active
        display: flex
    endstyle

    style .panel-section-title
        color: #a1a1aa
        font-size: 0.7rem
        font-weight: 700
        letter-spacing: 1px
        margin-bottom: 8px
        padding-bottom: 4px
    endstyle

    style .actor-list
        display: flex
        flex-direction: column
        gap: 6px
    endstyle

    style .actor-item
        background-color: #1e1e24
        border: 1px
        border-style: solid
        border-color: #2d2d34
        border-radius: 4px
        padding: 8px 12px
        font-size: 0.78rem
        color: #e4e4e7
        cursor: pointer
    endstyle

    style .variable-manager
        display: flex
        flex-direction: column
        gap: 12px
    endstyle

    style .action-btn
        background-color: #27272a
        border: 1px
        border-style: solid
        border-color: #3f3f46
        color: #ffffff
        padding: 6px 12px
        border-radius: 4px
        font-size: 0.75rem
        cursor: pointer
        font-weight: 600
        text-align: center
    endstyle

    style .variables-list
        display: flex
        flex-direction: column
        gap: 6px
    endstyle

    style .var-item
        display: flex
        align-items: center
        gap: 6px
        background-color: #18181b
        padding: 4px 6px
        border-radius: 4px
    endstyle

    style .var-name-input
        background: transparent
        border: none
        color: #ffffff
        font-size: 0.75rem
        width: 90px
    endstyle

    style .var-type-select
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        color: #a1a1aa
        font-size: 0.7rem
        border-radius: 3px
        padding: 2px
    endstyle

    style .var-indicator
        display: inline-block
        width: 8px
        height: 8px
        border-radius: 4px
    endstyle

    style .center-area
        display: flex
        flex-direction: column
        flex: 1
        background-color: #0c0c0e
    endstyle

    style .viewport-tab
        background: transparent
        border: none
        color: #a1a1aa
        padding: 10px 16px
        font-size: 0.78rem
        font-weight: 600
        cursor: pointer
    endstyle

    style .viewport-tab-active
        background-color: #0c0c0e
        color: #ffffff
    endstyle

    style .viewport-container
        display: none
        flex: 1
        position: relative
        overflow: hidden
    endstyle

    style .viewport-container-active
        display: flex
    endstyle

    style .viewport-3d
        width: 100%
        height: 100%
        background-color: #050508
    endstyle

    style .viewport-overlay
        position: absolute
        inset: 12px auto auto 12px
        display: flex
        flex-direction: column
        gap: 6px
        background-color: rgba(21, 21, 24, 0.8)
        padding: 8px
        border-radius: 6px
        border: 1px
        border-style: solid
        border-color: rgba(255, 255, 255, 0.08)
        z-index: 10
    endstyle

    style .overlay-label
        font-size: 0.7rem
        color: #71717a
        font-weight: 700
    endstyle

    style .overlay-btn
        background-color: #27272a
        border: 1px
        border-style: solid
        border-color: #3f3f46
        color: #ffffff
        padding: 4px 8px
        border-radius: 4px
        font-size: 0.72rem
        cursor: pointer
    endstyle

    style .blueprint-canvas
        flex: 1
        position: relative
        overflow: hidden
        background: #06060c radial-gradient(circle, #181828 1px, transparent 1px) 0px 0px / 20px 20px
    endstyle

    style .connections-svg
        position: absolute
        inset: 0px
        width: 100%
        height: 100%
        z-index: 1
    endstyle

    style .node-layer
        position: absolute
        inset: 0px
        z-index: 2
    endstyle

    style .node-block
        position: absolute
        width: 200px
        background-color: rgba(20, 20, 28, 0.95)
        border: 2px
        border-style: solid
        border-radius: 8px
        box-shadow: 0px 8px 24px rgba(0, 0, 0, 0.6)
    endstyle

    style .node-header
        padding: 8px 12px
        font-weight: 700
        font-size: 0.8rem
        color: #ffffff
        border-radius: 6px 6px 0px 0px
        cursor: move
    endstyle

    style .node-body
        display: flex
        justify-content: space-between
        padding: 10px
        gap: 10px
    endstyle

    style .flex-col-start
        display: flex
        flex-direction: column
        align-items: flex-start
    endstyle

    style .right-panel
        display: flex
        flex-direction: column
        width: 320px
        background-color: #121214
        padding: 12px
        gap: 12px
        overflow: auto
    endstyle

    style .outliner-container
        display: flex
        flex-direction: column
        gap: 4px
        max-height: 200px
        overflow: auto
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 4px
        padding: 6px
    endstyle

    style .outliner-item
        display: flex
        justify-content: space-between
        align-items: center
        padding: 6px 8px
        font-size: 0.78rem
        border-radius: 4px
        cursor: pointer
        color: #cbd5e1
    endstyle

    style .outliner-type
        font-size: 0.65rem
        color: #71717a
    endstyle

    style .details-container
        display: flex
        flex-direction: column
        gap: 12px
        flex: 1
    endstyle

    style .empty-details-text
        font-size: 0.78rem
        color: #71717a
        text-align: center
        margin-top: 20px
    endstyle

    style .details-section
        display: flex
        flex-direction: column
        gap: 8px
        background-color: #18181b
        padding: 10px
        border-radius: 6px
        border: 1px
        border-style: solid
        border-color: #27272a
    endstyle

    style .details-row
        display: flex
        justify-content: space-between
        align-items: center
        gap: 10px
    endstyle

    style .details-label
        font-size: 0.75rem
        color: #a1a1aa
        font-weight: 500
    endstyle

    style .details-value-input
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        color: #ffffff
        font-size: 0.75rem
        border-radius: 4px
        padding: 4px 8px
        width: 140px
    endstyle

    style .details-coord-row
        display: flex
        gap: 4px
        width: 160px
    endstyle

    style .coord-input-container
        display: flex
        align-items: center
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 4px
        padding: 2px 4px
        flex: 1
    endstyle

    style .coord-label
        font-size: 0.65rem
        font-weight: 800
        margin-right: 4px
    endstyle

    style .coord-label-x
        color: #ef4444
    endstyle

    style .coord-label-y
        color: #10b981
    endstyle

    style .coord-label-z
        color: #38bdf8
    endstyle

    style .coord-input
        background: transparent
        border: none
        color: #ffffff
        font-size: 0.7rem
        width: 100%
        padding: 0px
    endstyle

    style .resonance-sliders-grid
        display: grid
        grid-template-columns: 1fr 1fr 1fr 1fr
        gap: 6px
    endstyle

    style .slider-item
        display: flex
        flex-direction: column
        align-items: center
        gap: 4px
    endstyle

    style .slider-index
        font-size: 0.6rem
        color: #71717a
    endstyle

    style .slider-val-input
        width: 100%
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        color: #ffffff
        font-size: 0.75rem
        padding: 2px
        text-align: center
    endstyle

    style .bottom-panel
        display: flex
        flex-direction: column
        height: 200px
        background-color: #121214
    endstyle

    style .bottom-tab
        background: transparent
        border: none
        color: #a1a1aa
        padding: 8px 16px
        font-size: 0.75rem
        font-weight: 600
        cursor: pointer
    endstyle

    style .bottom-tab-active
        background-color: #121214
        color: #ffffff
    endstyle

    style .bottom-tab-content
        display: none
        flex: 1
        padding: 8px 12px
        overflow: auto
    endstyle

    style .bottom-tab-content-active
        display: flex
    endstyle

    style .content-drawer-layout
        display: flex
        gap: 16px
        width: 100%
        height: 100%
    endstyle

    style .folder-tree
        display: flex
        flex-direction: column
        width: 160px
        padding-right: 8px
        gap: 4px
    endstyle

    style .folder-item
        font-size: 0.75rem
        color: #a1a1aa
        padding: 4px 6px
        border-radius: 4px
        cursor: pointer
    endstyle

    style .folder-item-active
        background-color: #27272a
        color: #ffffff
        font-weight: 600
    endstyle

    style .asset-grid
        display: flex
        gap: 12px
        flex: 1
    endstyle

    style .asset-card
        display: flex
        flex-direction: column
        align-items: center
        justify-content: center
        width: 80px
        height: 80px
        background-color: #18181b
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 6px
        cursor: pointer
    endstyle

    style .asset-icon
        font-size: 1.5rem
        color: #e25c00
        margin-bottom: 6px
    endstyle

    style .asset-name
        font-size: 0.65rem
        color: #cbd5e1
        text-align: center
    endstyle

    style .console-output
        flex: 1
        background-color: #09090b
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 4px
        font-family: monospace
        font-size: 0.72rem
        padding: 8px
        overflow: auto
        color: #38bdf8
    endstyle

    style .console-line-info
        color: #10b981
    endstyle

    style .console-line-warn
        color: #f59e0b
    endstyle

    style .console-line-err
        color: #ef4444
    endstyle

    style .oscilloscope-panel
        flex: 1
        background-color: #09090b
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 4px
        position: relative
        overflow: hidden
    endstyle

    style .osc-canvas
        width: 100%
        height: 100%
        background-color: #060608
    endstyle

    style .timeline-container-layout
        display: flex
        flex-direction: column
        gap: 8px
        width: 100%
        padding: 8px
        background-color: #0c0c0e
        border: 1px
        border-style: solid
        border-color: #27272a
        border-radius: 4px
    endstyle

    style .timeline-controls
        display: flex
        gap: 8px
    endstyle

    style .timeline-slider-bar-container
        display: flex
        flex-direction: column
        gap: 4px
    endstyle

    style .timeline-slider
        width: 100%
        background-color: #18181b
        cursor: pointer
    endstyle

    style .timeline-label
        font-size: 0.72rem
        color: #71717a
    endstyle

    style .context-menu
        position: absolute
        display: none
        flex-direction: column
        width: 220px
        background-color: #0f0f1c
        border: 1px
        border-style: solid
        border-color: #2e2e4f
        border-radius: 6px
        box-shadow: 0px 8px 32px rgba(0,0,0,0.8)
        padding: 8px
        gap: 8px
        z-index: 1000
    endstyle

    style .menu-search
        background-color: #020204
        border: 1px
        border-style: solid
        border-color: #1a1a2b
        border-radius: 4px
        color: #fff
        padding: 6px 10px
        font-size: 0.75rem
    endstyle

    style .menu-items
        display: flex
        flex-direction: column
        max-height: 200px
        overflow: auto
        gap: 4px
    endstyle

    style .menu-item
        padding: 6px 8px
        color: #cbd5e1
        font-size: 0.75rem
        border-radius: 4px
        cursor: pointer
    endstyle

    style .item-cat
        color: #64748b
        font-weight: 700
    endstyle
endcomponent
@end
