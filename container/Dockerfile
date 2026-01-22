FROM ros:jazzy-ros-base-noble@sha256:c5705f613a6427d07be6f3d0aba40068e16c3dea05604e1c95c63eac79fea658 AS base

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
    ros-jazzy-ros2-control \
    ros-jazzy-ros2-controllers \
    i2c-tools libgpiod-dev && \
    apt-get autoremove -y && \
    rm -rf /var/lib/apt/lists/*

RUN rosdep init || true
RUN rosdep update

WORKDIR /ros2_ws
RUN echo "source /opt/ros/jazzy/setup.bash" >> /root/.bashrc
RUN mkdir src

CMD [ "bash" ]

# FROM base AS builder

# WORKDIR /ros2_ws
# COPY ./src ./src

# RUN rosdep install --from-paths src --ignore-src -r -y

# SHELL ["/bin/bash","-c"]
# RUN source /opt/ros/jazzy/setup.sh && \
#     colcon build --packages-select maquette_hardware maquette_bringup

# Pour accelerer le build, tester les options: --merge-install --cmake-args -DCMAKE_BUILD_TYPE=Release
