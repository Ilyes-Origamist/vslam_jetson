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
    
    bbox_pointcloud_node = Node(
        package='stereo_pointcloud',
        executable='bbox_pointcloud_node',
        name='bbox_pointcloud_node',
        output='screen',
        emulate_tty=True,
        parameters=[params_path]  # Load parameters for your node
    )

    return LaunchDescription([
        bbox_pointcloud_node
    ])