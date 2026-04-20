import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node

def generate_launch_description():
    pkg_share = get_package_share_directory('stereo_pointcloud')

    # Path to the general parameters file for your node
    params_path = os.path.join(pkg_share, 'config', 'params.yaml')
    
    # Path to the RealSense-specific configuration file
    rs_config_path = os.path.join(pkg_share, 'config', 'rs_d457_config.yaml')
    rviz_config_path = os.path.join(pkg_share, 'config', 'rs_d457.rviz')

    # RealSense launch file
    rs_launch_file = os.path.join(
        get_package_share_directory('realsense2_camera'),
        'launch', 'rs_launch.py'
    )

    realsense_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(rs_launch_file),
        # Use 'config_file' to pass the realsense-specific yaml file
        launch_arguments={'config_file': rs_config_path}.items()
    )

    bbox_pointcloud_node = Node(
        package='stereo_pointcloud',
        executable='bbox_pointcloud_node',
        name='bbox_pointcloud_node',
        output='screen',
        emulate_tty=True,
        parameters=[params_path]  # Load parameters for your node
    )

    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', rviz_config_path],
        output='screen'
    )

    return LaunchDescription([
        realsense_launch,
        bbox_pointcloud_node,
        rviz_node
    ])