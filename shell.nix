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

    export CC="${llvm.clang-unwrapped}/bin/clang"
    export CXX="${llvm.clang-unwrapped}/bin/clang++"
    export LLVM_PATH="${llvm.llvm}"

    mkdir -p .tmp_bin
    ln -sf ${llvm.llvm}/bin/llvm-rc .tmp_bin/rc
    export PATH="$PWD/.tmp_bin:$PATH"

    export GEODE_SDK="$HOME/.local/share/Geode/sdk"
    export PATH="$HOME/.local/bin:$PATH"

    echo "Android NDK path: $ANDROID_NDK_ROOT"
    echo "Ready to build Geode mod (Clean Environment)!"
  '';
}
