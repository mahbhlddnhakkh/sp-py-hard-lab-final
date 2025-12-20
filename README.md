# sp-py-hard-lab-final

## Build

```bash
sudo apt update
sudo apt install python3 python3-dev python3-venv pybind11-dev build-essential cmake git libomp-dev
```

```bash
python3 -m venv venv
pip install -r requirements.txt
cmake -S yuv-manipulations-pylib -B build
cmake --build build --config Release \
      -DPYTHON_LIBRARY_DIR=${workspaceFolder}/.venv/lib/python3.12/site-packages \
      -DPYTHON_EXECUTABLE=${workspaceFolder}/.venv/bin/python3 \
      -DMYYUV_USE_OPENMP=ON
bash install-myyuv_py.sh
bash copy-images-to-tmp.sh
```