FROM ros:jazzy-ros-base-noble@sha256:c5705f613a6427d07be6f3d0aba40068e16c3dea05604e1c95c63eac79fea658

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
    ros-jazzy-rmw-cyclonedds-cpp \
    i2c-tools \
    libgpiod-dev \
    ros-jazzy-xacro \
    ros-jazzy-ros2-control \
    ros-jazzy-ros2-controllers \
    ros-jazzy-cv-bridge \
    ros-jazzy-vision-opencv \
    ros-jazzy-image-transport \
    ros-jazzy-sensor-msgs && \
    apt-get autoremove -y && \
    rm -rf /var/lib/apt/lists/*

RUN rosdep init || true
RUN rosdep update

WORKDIR /ros2_ws

# COPY ./ros2_ws/src ./src

# RUN apt-get update && \
#     rosdep install --from-paths src --ignore-src -r -y --skip-keys "libgpiod" && \
#     rm -rf /var/lib/apt/lists/*

CMD ["/bin/bash", "-c", "source /opt/ros/jazzy/setup.bash && colcon build"]
