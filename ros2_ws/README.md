# docker 


```bash
docker build -t ros2pi-dev --target base .
docker build -t ros2pi-builder .
```

```bash
docker run -it --rm -v ~/implem/ros2_ws:/home/ros2_ws ros2pi-dev
```

```bash
. build_and_forward.sh
```