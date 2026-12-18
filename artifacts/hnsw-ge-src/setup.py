# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Build script for HNSW-GE Cython extensions.

Usage:
    python setup.py build_ext --inplace

This compiles all .pyx files generated from .ccp sources into
native Python extension modules (.pyd on Windows).
"""
from setuptools import setup, Extension
from Cython.Build import cythonize
import cygemm.snumblits
import os
import sys

# Compiler flags for performance
if sys.platform == 'win32':
    extra_compile_args = ['/O2', '/arch:AVX2']
    extra_link_args = []
else:
    extra_compile_args = ['-O3', '-march=native', '-ffast-math']
    extra_link_args = []

# Define all extension modules
extensions = [
    Extension(
        "ccp.native_asio",
        sources=["ccp/native_asio.pyx"],
        include_dirs=[cygemm.snumblits.get_include()],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.core.tri_hnsw",
        sources=["src/core/tri_hnsw.pyx"],
        include_dirs=[cygemm.snumblits.get_include()],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.physics.resonance_field",
        sources=["src/physics/resonance_field.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.physics.asio_receiver",
        sources=["src/physics/asio_receiver.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.compiler.acoustic_compiler",
        sources=["src/compiler/acoustic_compiler.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.rendering.holographic_renderer",
        sources=["src/rendering/holographic_renderer.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.cognition.aism_aizen",
        sources=["src/cognition/aism_aizen.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
    Extension(
        "src.ui.hypersurface_bridge",
        sources=["src/ui/hypersurface_bridge.pyx"],
        include_dirs=[cygemm.snumblits.get_include(), "src"],
        extra_compile_args=extra_compile_args,
        extra_link_args=extra_link_args,
    ),
]

setup(
    name="hnsw-ge",
    version="0.1.0",
    description="HNSW-GE: Hierarchical Navigable Small World Graph Engine",
    ext_modules=cythonize(
        extensions,
        compiler_directives={
            'language_level': 3,
            'boundscheck': False,
            'wraparound': False,
            'cdivision': True,
            'embedsignature': True,
        },
        annotate=False,  # Set to True to generate HTML annotation files
    ),
    packages=[
        'ccp',
        'src',
        'src.core',
        'src.physics',
        'src.compiler',
        'src.rendering',
        'src.cognition',
        'src.ui',
        'src.dist',
    ],
    zip_safe=False,
)
