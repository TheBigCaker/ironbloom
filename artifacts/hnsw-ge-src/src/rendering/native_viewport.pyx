# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

import sys
import ctypes
import math
import time

try:
    import glfw
    from OpenGL.GL import *
    from OpenGL.GL.shaders import compileProgram, compileShader
except ImportError:
    pass # Will be handled at runtime

# Import HNSW-GE core engines
try:
    from src.physics.resonance_field import ResonanceField
    from src.core.tri_hnsw import TriHNSWGraph
    from src.rendering.holographic_renderer import HolographicRenderer
except ImportError:
    pass

VERTEX_SHADER = """
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aIntensity;

out vec3 ourColor;
out float ourIntensity;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    gl_PointSize = max(5.0, aIntensity * 25.0);
    ourColor = aColor;
    ourIntensity = aIntensity;
}
"""

FRAGMENT_SHADER = """
#version 330 core
in vec3 ourColor;
in float ourIntensity;
out vec4 FragColor;

void main()
{
    // Soft circular particle
    vec2 circCoord = 2.0 * gl_PointCoord - 1.0;
    float dist = dot(circCoord, circCoord);
    if (dist > 1.0) {
        discard;
    }
    // Radial glowing gradient
    float alpha = ourIntensity * (1.0 - dist);
    FragColor = vec4(ourColor, alpha);
}
"""

class NativeViewport:
    """
    Direct zero-dependency Native Viewport for HNSW-GE graphics pipeline.
    Replaces Unreal Engine Viewport. Renders Holographic Vertex buffers dynamically.
    """
    cpdef object __init__(object self, object width=1280, object height=720, object title="HNSW-GE Autonomous GPU Viewport"):
        self.width = width
        self.height = height
        self.title = title
        self.window = None
        self.shader = None
        self.vao = None
        self.vbo = None
        
        # Interactive Camera
        self.camera_pos = [0.0, 15.0, 35.0]
        self.camera_front = [0.0, -0.3, -1.0]
        self.camera_up = [0.0, 1.0, 0.0]
        self.yaw = -90.0
        self.pitch = -15.0
        self.last_x = width / 2.0
        self.last_y = height / 2.0
        self.first_mouse = True
        self.keys = {}
        self.delta_time = 0.0
        self.last_frame = 0.0

        # DSP Text Rendering buffers
        self.text_vao = None
        self.text_vbo = None

    cpdef object init_engine(object self):
        if not glfw.init():
            raise Exception("GLFW initialization failed. Unable to hook hardware graphics pipeline.")
        
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 3)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 3)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        
        self.window = glfw.create_window(self.width, self.height, self.title, None, None)
        if not self.window:
            glfw.terminate()
            raise Exception("Failed to open GPU Window.")
            
        glfw.make_context_current(self.window)
        
        # Register input callbacks
        glfw.set_cursor_pos_callback(self.window, self.mouse_callback)
        glfw.set_key_callback(self.window, self.key_callback)
        # Capture mouse for FPS camera
        glfw.set_input_mode(self.window, glfw.CURSOR, glfw.CURSOR_DISABLED)
        
        # Enable holographic visual rules
        glEnable(GL_DEPTH_TEST)
        glEnable(GL_PROGRAM_POINT_SIZE)
        glEnable(GL_BLEND)
        glBlendFunc(GL_SRC_ALPHA, GL_ONE) # Additive light blending for wave amplitudes

        # Compile GPU Shaders
        self.shader = compileProgram(
            compileShader(VERTEX_SHADER, GL_VERTEX_SHADER),
            compileShader(FRAGMENT_SHADER, GL_FRAGMENT_SHADER)
        )
        
        # Gen GPU Buffers
        self.vao = glGenVertexArrays(1)
        self.vbo = glGenBuffers(1)
        
        self.text_vao = glGenVertexArrays(1)
        self.text_vbo = glGenBuffers(1)

    cpdef object update_vram_buffer(object self, object renderer, object field, object world):
        """Packs and streams the physical ResonanceField values into the GPU Memory Block."""
        voxels = renderer.render_frame_legacy(field, world)
        if not voxels:
            return 0
            
        data = []
        for v in voxels:
            data.extend(v["pos"])
            data.extend([c / 255.0 for c in v["color"]])
            data.append(v["intensity"])
            
        # Raw C-Float pointer map
        vertex_data = (ctypes.c_float * len(data))(*data)
        
        glBindVertexArray(self.vao)
        glBindBuffer(GL_ARRAY_BUFFER, self.vbo)
        glBufferData(GL_ARRAY_BUFFER, ctypes.sizeof(vertex_data), vertex_data, GL_DYNAMIC_DRAW)
        
        # Map Stride format matching HolographicRenderer's struct: XYZ (12 bytes), RGB (12 bytes), Intensity (4 bytes)
        stride = 7 * 4
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(0))
        glEnableVertexAttribArray(0)
        
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(12))
        glEnableVertexAttribArray(1)
        
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(24))
        glEnableVertexAttribArray(2)
        
        return len(voxels)

    cpdef object mouse_callback(object self, object window, object xpos, object ypos):
        if self.first_mouse:
            self.last_x = xpos
            self.last_y = ypos
            self.first_mouse = False

        xoffset = xpos - self.last_x
        yoffset = self.last_y - ypos # reversed since y-coordinates range from bottom to top
        self.last_x = xpos
        self.last_y = ypos

        sensitivity = 0.1
        xoffset *= sensitivity
        yoffset *= sensitivity

        self.yaw += xoffset
        self.pitch += yoffset

        if self.pitch > 89.0:
            self.pitch = 89.0
        if self.pitch < -89.0:
            self.pitch = -89.0

        import math
        front_x = math.cos(math.radians(self.yaw)) * math.cos(math.radians(self.pitch))
        front_y = math.sin(math.radians(self.pitch))
        front_z = math.sin(math.radians(self.yaw)) * math.cos(math.radians(self.pitch))
        
        # Normalize front
        mag = math.sqrt(front_x**2 + front_y**2 + front_z**2)
        self.camera_front = [front_x/mag, front_y/mag, front_z/mag]

    cpdef object key_callback(object self, object window, object key, object scancode, object action, object mods):
        if key == glfw.KEY_ESCAPE and action == glfw.PRESS:
            glfw.set_window_should_close(window, True)
        if action == glfw.PRESS:
            self.keys[key] = True
        elif action == glfw.RELEASE:
            self.keys[key] = False

    cpdef object process_input(object self):
        camera_speed = 25.0 * self.delta_time
        import math
        
        # normalize front
        fx, fy, fz = self.camera_front
        
        if self.keys.get(glfw.KEY_W):
            self.camera_pos[0] += fx * camera_speed
            self.camera_pos[1] += fy * camera_speed
            self.camera_pos[2] += fz * camera_speed
        if self.keys.get(glfw.KEY_S):
            self.camera_pos[0] -= fx * camera_speed
            self.camera_pos[1] -= fy * camera_speed
            self.camera_pos[2] -= fz * camera_speed
        if self.keys.get(glfw.KEY_A) or self.keys.get(glfw.KEY_D):
            # calculate right vector
            rx = fy * self.camera_up[2] - fz * self.camera_up[1]
            ry = fz * self.camera_up[0] - fx * self.camera_up[2]
            rz = fx * self.camera_up[1] - fy * self.camera_up[0]
            mag = math.sqrt(rx**2 + ry**2 + rz**2)
            rx, ry, rz = rx/mag, ry/mag, rz/mag
            
            if self.keys.get(glfw.KEY_A):
                self.camera_pos[0] -= rx * camera_speed
                self.camera_pos[1] -= ry * camera_speed
                self.camera_pos[2] -= rz * camera_speed
            if self.keys.get(glfw.KEY_D):
                self.camera_pos[0] += rx * camera_speed
                self.camera_pos[1] += ry * camera_speed
                self.camera_pos[2] += rz * camera_speed

    cpdef object draw_frame(object self, object num_points):
        import time
        current_frame = time.time()
        self.delta_time = current_frame - self.last_frame
        self.last_frame = current_frame
        
        self.process_input()
        
        """Executes a single hardware frame draw call."""
        if num_points == 0:
            glfw.swap_buffers(self.window)
            glfw.poll_events()
            return
            
        glClearColor(0.02, 0.02, 0.04, 1.0)
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)
        
        glUseProgram(self.shader)
        
        import ccp.stdlib# Interactive Camera View Matrix (LookAt)
        eye = cygemm.snumblits.array(self.camera_pos, dtype=cygemm.snumblits.float32)
        f_vec = cygemm.snumblits.array(self.camera_front, dtype=cygemm.snumblits.float32)
        up = cygemm.snumblits.array(self.camera_up, dtype=cygemm.snumblits.float32)
        
        s_vec = cygemm.snumblits.cross(f_vec, up)
        s_vec_norm = cygemm.snumblits.linalg.norm(s_vec)
        if s_vec_norm > 0:
            s_vec /= s_vec_norm
        u_vec = cygemm.snumblits.cross(s_vec, f_vec)
        
        fov = math.radians(45.0)
        aspect = self.width / self.height
        near = 0.1
        far = 100.0
        f = 1.0 / math.tan(fov / 2.0)
        projection = cygemm.snumblits.zeros((4, 4), dtype=cygemm.snumblits.float32)
        projection[0, 0] = f / aspect
        projection[1, 1] = f
        projection[2, 2] = (far + near) / (near - far)
        projection[2, 3] = -1.0
        projection[3, 2] = (2.0 * far * near) / (near - far)
        
        center = cygemm.snumblits.array([0.0, 10.0, 0.0], dtype=cygemm.snumblits.float32)
        up = cygemm.snumblits.array([0.0, 1.0, 0.0], dtype=cygemm.snumblits.float32)
        
        f_vec = center - eye
        f_vec /= cygemm.snumblits.linalg.norm(f_vec)
        s_vec = cygemm.snumblits.cross(f_vec, up)
        s_vec /= cygemm.snumblits.linalg.norm(s_vec)
        u_vec = cygemm.snumblits.cross(s_vec, f_vec)
        
        view = cygemm.snumblits.identity(4, dtype=cygemm.snumblits.float32)
        view[0, :3] = s_vec
        view[1, :3] = u_vec
        view[2, :3] = -f_vec
        view[0, 3] = -cygemm.snumblits.dot(s_vec, eye)
        view[1, 3] = -cygemm.snumblits.dot(u_vec, eye)
        view[2, 3] = cygemm.snumblits.dot(f_vec, eye)
        
        model = cygemm.snumblits.identity(4, dtype=cygemm.snumblits.float32)
        
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "projection"), 1, GL_FALSE, projection.T)
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "view"), 1, GL_FALSE, view.T)
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "model"), 1, GL_FALSE, model.T)
        
        glBindVertexArray(self.vao)
        glDrawArrays(GL_POINTS, 0, num_points)
        
        # We can call text overlay rendering here later
        
        # Text rendering or other passes can happen after this, before present()

    cpdef object draw_dsp_text(object self, object text, object x_start, object y_start, object dsp_tension, object dsp_gauge):
        """
        Renders 2D text where the intensity and color is physically driven 
        by the hardware DSP tension and gauge metrics.
        """
        if not text: return
        
        # Simple bitmap pixel mapping for characters (5x5 grid)
        # We dynamically instance these points and pipe DSP physics into them
        font_map = {
            'A': [ (1,0),(2,0),(3,0), (0,1),(4,1), (0,2),(1,2),(2,2),(3,2),(4,2), (0,3),(4,3), (0,4),(4,4) ],
            'T': [ (0,4),(1,4),(2,4),(3,4),(4,4), (2,3), (2,2), (2,1), (2,0) ],
            'E': [ (0,0),(1,0),(2,0),(3,0),(4,0), (0,1), (0,2),(1,2),(2,2), (0,3), (0,4),(1,4),(2,4),(3,4),(4,4) ],
            'S': [ (0,0),(1,0),(2,0),(3,0),(4,0), (4,1), (0,2),(1,2),(2,2),(3,2),(4,2), (0,3), (0,4),(1,4),(2,4),(3,4),(4,4) ],
            'I': [ (1,4),(2,4),(3,4), (2,3), (2,2), (2,1), (1,0),(2,0),(3,0) ],
            'N': [ (0,0),(0,1),(0,2),(0,3),(0,4), (1,3), (2,2), (3,1), (4,0),(4,1),(4,2),(4,3),(4,4) ],
            'O': [ (1,0),(2,0),(3,0), (0,1),(4,1), (0,2),(4,2), (0,3),(4,3), (1,4),(2,4),(3,4) ],
            'D': [ (0,0),(1,0),(2,0),(3,0), (0,1),(4,1), (0,2),(4,2), (0,3),(4,3), (0,4),(1,4),(2,4),(3,4) ],
            'P': [ (0,0),(0,1),(0,2),(0,3),(0,4), (1,4),(2,4),(3,4), (4,3), (1,2),(2,2),(3,2) ],
            '-': [ (1,2),(2,2),(3,2) ],
            '1': [ (2,0),(2,1),(2,2),(2,3),(1,3),(2,4) ],
            '5': [ (0,4),(1,4),(2,4),(3,4),(4,4), (0,3), (0,2),(1,2),(2,2),(3,2),(4,2), (4,1), (0,0),(1,0),(2,0),(3,0),(4,0) ],
            '0': [ (1,0),(2,0),(3,0), (0,1),(4,1),(3,1), (0,2),(4,2),(2,2), (0,3),(4,3),(1,3), (1,4),(2,4),(3,4) ],
            '.': [ (2,0) ]
        }
        
        data = []
        char_spacing = 0.05
        
        # DSP physics mapped to visual intensity and jitter
        jitter_x = math.sin(time.time() * dsp_gauge) * 0.01 * (dsp_tension / 150.0)
        jitter_y = math.cos(time.time() * dsp_gauge) * 0.01 * (dsp_tension / 150.0)
        
        # Color dynamically shifts from blue to red as tension approaches 150.0
        heat = min(1.0, max(0.0, dsp_tension / 150.0))
        r = heat
        g = 0.5 * (1.0 - heat)
        b = 1.0 - heat
        
        for i, char in enumerate(text.upper()):
            pixels = font_map.get(char, [])
            for px, py in pixels:
                # Orthographic projection directly mapped (scale 0.01 for NDC)
                vx = x_start + (i * char_spacing) + (px * 0.008) + jitter_x
                # y is inverted in NDC
                vy = y_start - (py * 0.012) + jitter_y
                vz = 0.0
                
                data.extend([vx, vy, vz])
                data.extend([r, g, b])
                data.append(1.0 + (heat * 2.0)) # Intensity
                
        if not data: return
        
        vertex_data = (ctypes.c_float * len(data))(*data)
        glBindVertexArray(self.text_vao)
        glBindBuffer(GL_ARRAY_BUFFER, self.text_vbo)
        glBufferData(GL_ARRAY_BUFFER, ctypes.sizeof(vertex_data), vertex_data, GL_DYNAMIC_DRAW)
        
        stride = 7 * 4
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(0))
        glEnableVertexAttribArray(0)
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(12))
        glEnableVertexAttribArray(1)
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, ctypes.c_void_p(24))
        glEnableVertexAttribArray(2)
        
        import ccp.stdlib# Since we use NDC coordinates directly, use Identity Matrix
        ident = cygemm.snumblits.identity(4, dtype=cygemm.snumblits.float32)
        
        glUseProgram(self.shader)
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "projection"), 1, GL_FALSE, ident.T)
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "view"), 1, GL_FALSE, ident.T)
        glUniformMatrix4fv(glGetUniformLocation(self.shader, "model"), 1, GL_FALSE, ident.T)
        
        glDrawArrays(GL_POINTS, 0, len(data) // 7)

    cpdef object present(object self):
        glfw.swap_buffers(self.window)
        glfw.poll_events()

    cpdef object should_close(object self):
        return glfw.window_should_close(self.window)
        
    cpdef object close(object self):
        glfw.terminate()
