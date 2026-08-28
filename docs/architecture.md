# Vaeron Engine Documentation

## 1. Scope and Conventions
## 2. Architecture Overview
   2.1 Layers and dependency rules
## 3. Ownership Model
   3.1 Vocabulary (raw / handle)
   3.2 Root object graph
   3.3 Ownership table

# 1. Scope and Conventions
This document describes engine architecture, subsystem ownership and lifecycle. It does not
document individual APIs or build setup.

# 2. Dependencies (handled via CMake)

- Volk - Vulkan function loader
- VMA - Vulkan Memory Allocator
- spdlog - logging
- Doctest - Unit tests
