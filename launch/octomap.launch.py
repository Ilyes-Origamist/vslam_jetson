from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os

def generate_launch_description():
    rviz_config = os.path.join(
        get_package_share_directory('stereo_pointcloud'),
        'config', 'octomap.rviz'
    )

    return LaunchDescription([
        Node(
            package='octomap_server',
            executable='octomap_server_node',
            name='octomap_server',
            remappings=[('cloud_in', '/liorf/mapping/cloud_registered')],
            parameters=[{
                'resolution': 0.05,
                'frame_id': 'odom',
                'base_frame_id': 'lidar_link',
                'sensor_model.max_range': 60.0,
                'filter_ground': True,
                'point_cloud_max_z': 2.5,
                'point_cloud_min_z': 0.0,
            }]
        ),
        Node(
            package='rviz2',
            executable='rviz2',
            name='rviz2',
            arguments=['-d', rviz_config]
        ),
        Node(
            package='stereo_pointcloud',
            executable='tf_broadcaster',
            name='tf_broadcaster',
            output='screen'
        )
    ])