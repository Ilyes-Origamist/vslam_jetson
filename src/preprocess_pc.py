import open3d as o3d
import numpy as np

def preprocess_point_cloud(pcd, voxel_size=0.005):
    """
    Cleans and prepares a point cloud for grasp synthesis.
    :param pcd: o3d.geometry.PointCloud object
    :param voxel_size: Size of the voxel for downsampling (in meters)
    """
    
    # 1. Voxel Downsampling
    # This keeps the point cloud manageable for real-time humanoid controllers
    pcd_down = pcd.voxel_down_sample(voxel_size=voxel_size)
    print(f"Downsampled from {len(pcd.points)} to {len(pcd_down.points)} points.")

    # 2. Statistical Outlier Removal
    # Critical for RealSense cameras to remove 'salt and pepper' noise
    # nb_neighbors: Number of neighbors to analyze for each point
    # std_ratio: Standard deviation multiplier (lower = more aggressive)
    cl, ind = pcd_down.remove_statistical_outlier(nb_neighbors=20, std_ratio=2.0)
    pcd_clean = pcd_down.select_by_index(ind)

    # 3. ROI (Region of Interest) Cropping / Passthrough Filter
    # Assuming the 'large object' is roughly 0.3m to 1.5m in front of the camera
    bbox = o3d.geometry.AxisAlignedBoundingBox(
        min_bound=(-0.5, -0.5, 0.3), # x, y, z
        max_bound=(0.5, 0.5, 1.5)
    )
    pcd_cropped = pcd_clean.crop(bbox)

    return pcd_cropped

# Usage Example:
# raw_pcd = o3d.io.read_point_cloud("realsense_capture.pcd") 
# processed_pcd = preprocess_point_cloud(raw_pcd)
# o3d.visualization.draw_geometries([processed_pcd])