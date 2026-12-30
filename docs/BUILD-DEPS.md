# Reproducible Build Dependencies

All external build inputs for Cozy FM-1 Games are inventoried and pinned in [`tools/build_deps.json`](../tools/build_deps.json) and verified by [`tools/verify_deps.py`](../tools/verify_deps.py).

## Pinned Inputs

| Input | Source | Pin / Verification |
| --- | --- | --- |
| JieLi AC79 SDK | `https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git` | Tag `AC79NN_SDK_V1.2.1_2023-12-13`, commit `d179b4484759423312073f5fbb232501aa491047`, SHA-256 of `uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin` |
| JieLi Linux Toolchain | `https://pkgman.jieliapp.com/s/linux-toolchain` | Release `jieli-linux-toolchains-20260730.1`, SHA-256 of `pi32v2/bin/clang`, `pi32v2/bin/ld`, `common/bin/objcopy`, `common/bin/objdump` |
| Python (CI) | `actions/setup-python` | Python `3.12` + `requirements-ci.txt` (`Pillow==11.2.1`) |
| Docker (non-x86_64 Linux hosts) | Docker Hub | `debian:bookworm-slim` (override with `JIELI_DOCKER_IMAGE`) |
| GitHub Actions | `.github/workflows/*.yml` | Pinned action versions across CI and release workflows |

## Verifying Local Inputs

```sh
python3 tools/verify_deps.py \
  --sdk "${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}" \
  --toolchain "${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
```

`tools/build.py` runs this verification automatically before compiling and **fails** on any digest mismatch. For local non-release experiments with an alternate SDK/toolchain, pass `--allow-unverified-deps` (or `ALLOW_UNVERIFIED_DEPS=1`); `--release` builds always enforce strict verification.
