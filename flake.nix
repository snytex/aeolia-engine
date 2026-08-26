
{
  description = "a vulkan game engine";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }: let
    pkgs = nixpkgs.legacyPackages.x86_64-linux;
  in {
    devShells.x86_64-linux.default = pkgs.mkShell {
      packages = with pkgs; [
        # Build tools
        cmake
        ninja
        gcc
        clang-tools  # clangd + clang-format

        # Vulkan
        vulkan-loader
        vulkan-headers
        vulkan-validation-layers
        vulkan-tools        # vulkaninfo, vkcube
        shaderc             # glslc for shader compilation

        # Volk (Vulkan loader meta-loader)
        volk

        # VMA (Vulkan Memory Allocator)
        vulkan-memory-allocator

        # Window / input
        glfw

        # Math
        glm

        # Debugging
        renderdoc
      ];

      # Vulkan needs to know where the ICD and layers are
      shellHook = ''
        export VK_LAYER_PATH="${pkgs.vulkan-validation-layers}/share/vulkan/explicit_layer.d"
        export LD_LIBRARY_PATH="${pkgs.vulkan-loader}/lib:$LD_LIBRARY_PATH"
        echo "vaeron dev shell ready"
      '';
    };
  };
}
