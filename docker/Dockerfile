FROM ros:jazzy-ros-base-noble@sha256:c5705f613a6427d07be6f3d0aba40068e16c3dea05604e1c95c63eac79fea658

ARG USERNAME=dev
ARG USER_UID=1000
ARG USER_GID=1000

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

RUN if getent passwd $USER_UID; then userdel -r $(getent passwd $USER_UID | cut -d: -f1); fi && \
    if getent group $USER_GID; then groupdel $(getent group $USER_GID | cut -d: -f1); fi && \
    groupadd --gid $USER_GID $USERNAME && \
    useradd --uid $USER_UID --gid $USER_GID -m $USERNAME && \
    echo $USERNAME ALL=\(root\) NOPASSWD:ALL > /etc/sudoers.d/$USERNAME && \
    chmod 0440 /etc/sudoers.d/$USERNAME

RUN rosdep init || true
RUN rosdep update

USER $USERNAME
WORKDIR /home/$USERNAME/ros2_ws

CMD ["/bin/bash", "-c", "source /opt/ros/jazzy/setup.bash && colcon build"]
