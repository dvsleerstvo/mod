{ pkgs ? import <nixpkgs> { 
    config.allowUnfree = true;
} 
}:

let
  llvm = pkgs.llvmPackages_19;
in
pkgs.mkShell {
  buildInputs = with pkgs; [
    unzip
    curl
    git
    cmake
    ninja
    sccache
    llvm.llvm
    llvm.lld
    llvm.clang-unwrapped
  ];

  shellHook = ''
    export NIX_HARDENING_ENABLE=""
    export NIX_CC_WRAPPER_FLAGS_SET=1
    export NIX_DONT_SET_RPATH=1
    export NIX_NO_SELF_RPATH=1

    export LLVM_VER="19"
    export CLANG_VER="19"
    export CC="${llvm.clang-unwrapped}/bin/clang"
    export CXX="${llvm.clang-unwrapped}/bin/clang++"
    export LLVM_PATH="${llvm.llvm}"
    export CLANG_RESOURCE_DIR="${llvm.clang-unwrapped}/lib/clang/19"

    mkdir -p .tmp_bin
    ln -sf ${llvm.llvm}/bin/llvm-rc .tmp_bin/rc
    export PATH="$PWD/.tmp_bin:${llvm.clang-unwrapped}/bin:${llvm.llvm}/bin:$PATH"

    export GEODE_SDK="$HOME/.local/share/Geode/sdk"
    export PATH="$HOME/.local/bin:$PATH"

    export CMAKE_BUILD_PARALLEL_LEVEL=$(nproc)
    export CMAKE_GENERATOR="Ninja"

    echo "Android NDK path: $ANDROID_NDK_ROOT"
    echo "Ready to build Geode mod (Clean Environment)!"
  '';
}
