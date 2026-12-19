# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

from setuptools import setup, Extension
from Cython.Build import cythonize
import sys
import os

hnsw_ge_root = os.path.dirname(os.path.abspath(__file__))
cygemm_path = os.path.join(os.path.dirname(hnsw_ge_root), "CCP-C-Cython-Python")

extensions = [
    Extension(
        "ccp.native_asio",
        sources=["ccp/native_asio.pyx"],
        extra_compile_args=['/O2', '/arch:AVX2'] if sys.platform == 'win32' else ['-O3', '-march=native'],
    ),
    Extension(
        "cygemm.real_kernels",
        sources=["cygemm/real_kernels.pyx"],
        include_dirs=[os.path.join(cygemm_path, "cygemm")],
        extra_compile_args=['/O2', '/arch:AVX2'] if sys.platform == 'win32' else ['-O3', '-march=native'],
    ),
]

setup(
    name="hnsw-ge-kernels",
    ext_modules=cythonize(
        extensions,
        compiler_directives={
            'language_level': 3,
            'boundscheck': False,
            'wraparound': False,
            'cdivision': True,
        },
    ),
)