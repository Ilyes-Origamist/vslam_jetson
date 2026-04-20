
# 
## How to run
```sh
ros2 launch stereo_pointcloud test.launch.py
```
Or
```sh
ros2 launch realsense2_camera rs_launch.py depth_module.depth_profile:=640x480x15 pointcloud.enable:=true
```


## PointCloud2 to Occupancy Grid

Record map and odom data:
```sh
rosbag record -O /src/robosense_fast_lio/Log/mapping_odom_fastlio.bag
```
Convert to ROS2 bag file (.db3)
```sh
rosbags-convert --src mapping_odom_fastlio.bag --dst mapping_data_fastlio_ros2/
```

launch octomap in ROS2 (after downloading it and building the workspace) using my launch file:
```sh
ros2 launch stereo_pointcloud octomap.launch.py
```

Play the bag file in ROS2 in slow motion
```sh
ros2 bag play mapping_data_fastlio_ros2/mapping_data_fastlio_ros2.db3 --rate 0.25
```

Save the map
```sh
ros2 run nav2_map_server map_saver_cli -f ~/map_fastlio --ros-args -r map:=/projected_map
```



## Run Simulation with Turtlebot4
```sh
sudo apt update
```
IMPORTANT: use Ignition Gazebo or Gazebo Ionic instead of gazebo classic. Remove gazebo classic if necessary:
```sh
sudo apt purge gazebo11* libgazebo11* gz-sim9*
sudo apt purge gazebo11 gazebo11-common gazebo11-plugin-base libgazebo11*
# Purge Gazebo Classic core and its common files
sudo apt purge gazebo gazebo-common gazebo-plugin-base libgazebo-dev libgazebo11-dev
```
Additionally, you can run `sudo apt autoremove` but be careful with this command as it may break some of your other projects.       

Clone turtlebot4 package into workspace:
```sh
cd ~/ros2_ws/src
git clone -b humble https://github.com/turtlebot/turtlebot4.git
```
Or install it using apt:
```sh
sudo apt install ros-humble-turtlebot4-description \
ros-humble-turtlebot4-msgs \
ros-humble-turtlebot4-navigation \
ros-humble-turtlebot4-node
```
Install dependencies using `rosdep`:
```sh
cd ~/ros2_ws
rosdep install --from-path src -yi --rosdistro humble
```

Build the packages using symbolic links:
```sh
source /opt/ros/humble/setup.bash
colcon build --symlink-install
```

Or
```sh
colcon build --symlink-install --packages-select stereo_pointcloud && source install/setup.bash
```

Install
```sh
sudo apt update
sudo apt install ros-humble-irobot-create-control ros-humble-irobot-create-description
```

Launch Ignition Gazebo and spawn Turtlebot4:
```sh
ros2 launch turtlebot4_ignition_bringup turtlebot4_ignition.launch.py
```

Launch test node:
```sh
ros2 launch stereo_pointcloud simulation_test.launch.py
```



```sh
ros2 launch realsense2_camera rs_launch.py config_file:=/home/ilyes/ros2_ws/src/stereo_pointcloud/config/rs_d457_config.yaml
```

See Nvidia ROS packages:
https://nvidia-isaac-ros.github.io/repositories_and_packages/index.html

Useful packages:

DNN-based depth estimation
https://nvidia-isaac-ros.github.io/repositories_and_packages/isaac_ros_dnn_stereo_depth/index.html



For state-of-the-art object detection and segmentation methods, see: https://bop.felk.cvut.cz/leaderboards/


References:
SyntheticaDETR (Nvidia Isaac):      
https://catalog.ngc.nvidia.com/orgs/nvidia/teams/isaac/models/synthetica_detr?version=1.0.0
ROS2 Packages for graspable and non-graspable objects:
- `isaac_ros_rtdetr`: uses SyntheticaDETR model developped by Nvidia.    
- `isaac_ros_detectnet`: uses DetectNetV2 model developped by Nvidia.
- `isaac_ros_yolov8`: uses YOLOv8

https://nvidia-isaac-ros.github.io/repositories_and_packages/isaac_ros_object_detection/index.html


Tutorial:       
https://nvidia-isaac-ros.github.io/repositories_and_packages/isaac_ros_object_detection/isaac_ros_rtdetr/index.html






## Debug IMU
If using your laptop:
```sh
# Download the official Intel RealSense udev rules
wget https://raw.githubusercontent.com/IntelRealSense/librealsense/master/config/99-realsense-libusb.rules

sudo cp 99-realsense-libusb.rules /etc/udev/rules.d/

# Reload udev rules
sudo udevadm control --reload-rules
sudo udevadm trigger

# Replug your camera
```

## Try Nvidia Docker
```sh
# Install NVIDIA Container Toolkit first
sudo apt install nvidia-container-toolkit
sudo systemctl restart docker

# Then use their isaac_ros_common scripts
git clone https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_common
cd isaac_ros_common
./scripts/run_dev.sh
```

```sh
nvidia-smi  # check driver
nvcc --version  # check CUDA
# Compute capability lookup: https://developer.nvidia.com/cuda-gpus
```