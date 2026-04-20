import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node

def generate_launch_description():
    pkg_share = get_package_share_directory('stereo_pointcloud')

    rs_config_path = os.path.join(pkg_share, 'config', 'rs_d457_config.yaml')
    rviz_config_path = os.path.join(pkg_share, 'config', 'rs_d457.rviz')

    rs_launch_file = os.path.join(
        get_package_share_directory('realsense2_camera'),
        'launch', 'rs_launch.py'
    )

    realsense_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(rs_launch_file),
        launch_arguments=[('config_file', rs_config_path)]  # pass as list of tuples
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
        rviz_node
    ])