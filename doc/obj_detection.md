

# Intelligent Object Grasping Based on Deep Learning


## Hardware
Intel RealSense D457 depth camera.      
It has the same ??? as the D455.        
- In 'USB' mode, it is detected as a D455
- In 'MIPI' mode with a GMSL cable, 

Note:       
Inside the casing of a D457 camera, it has the same camera 'depth module' circuit board that a D455 has. So its calibration is indeed comparable to a D455.

A D457 operating in USB mode and detected as D455 has the same feature-set and performance as a D455.

If the camera's operating mode was changed to 'MIPI' and used with a GMSL cable instead of a USB cable, the calibration would still be the same as when it was operating as a D455 in USB mode.

### Calibration
**Intrinsic and Extrinsic Calibration**     
The Intel RealSense come calibrated from the factory with quite good parameters.     
If you need to perform a calibration, it is recommended to use one of the official RealSense calibration tools, as a tool not created by Intel will not be able to save a calibration permanently to the camera hardware.       

In case calibration goes wrong, it is possible to factory reset the camera using the RS Viewer tool:             
https://github.com/realsenseai/librealsense/issues/10182#issuecomment-1019854487


**Hand-Eye Calibration**


## The Approach:

### 1. Object detection: 
get the bounding box of the detected object.
### 2. Semantic Segmentation:
Remove background from the bounding box and extract the boundaries of the object.       
We can use a Statistical Outlier Removal or Radius Outlier Removal after performing segmentation to cleanup outliers.

It would not be neecssary to run object detection in order to perform segmentation: one needs to get a clean point cloud of the objects to grasp, not necessarily what object if we know their location: if we now the coordinates of the rack containing the desired part, we can just send goal for the robot to go there. Additionally, we can just apply filters on the dense depth map to keep only graspable objects (clutter). Example of filters: 
- Pass-through distance filter (required),
- RANSAC Plane Fitting: mathematically finds the largest flat surface in the scene (the table or floor) and removes it.
- Statistical Outlier Removal (SOR): This removes the noise from the LiDAR/Depth camera, which is essential for Contact-GraspNet to avoid "ghost" grasps in thin air.

Best approach is to use unknown object instance segmentation (UIOS) to segment unseen objects.

See:        
[15] Y. Xiang, C. Xie, A. Mousavian, and D. Fox, “Learning rgb-d feature
embeddings for unseen object instance segmentation,” Conference on
Robotic Learning(CORL), 2020.       
[16] C. Xie, Y. Xiang, A. Mousavian, and D. Fox, “The best of both
modes: Separately leveraging rgb and depth for unseen object instance
segmentation,” in Conference on Robot Learning (CoRL), 2019.

### 3. Point Cloud Completion (Filling the Gaps):
Use a point completion network (PCN, 3DSGrasp), shape completion algorithm or a diffusion model. These methods use deep learning to "guess" the occluded back side of the object based on its front symmetry.

Object matching:        
See: [`rail_mesh_icp`](https://wiki.ros.org/rail_mesh_icp)

### 4. Grasp Synthesis: 
- **Unimanual:** If the object is sufficiently small or has a handle, use one hand. Methods: search for antipodal points (two points where the surface normals point directly at each other).
- **Bimanual (two hands):** For a large object, we need a coordinated pair of grasps. Methods: Deep learning-based: take point cloud as input and a grasp pair as output. BiGraspFormer (transformer-based), Dex-Net, Contact-GraspNet or GraspNet-1Billion.

For low-latency models with weaker configuration requirements:
- **1. [PointNetGPD](https://github.com/lianghongzhuo/PointNetGPD?tab=readme-ov-file)**

This is arguably the gold standard for lightweight, point-cloud-based grasp evaluation on edge devices.

    How it works: Instead of processing the entire scene at once, it geometrically samples candidate grasp regions and feeds only the points inside the gripper's closing volume into a highly stripped-down PointNet architecture.

    Why it fits the Orin 4GB: PointNet is notoriously lightweight because it processes unordered point sets using simple multi-layer perceptrons (MLPs) and max-pooling. It completely avoids the heavy memory overhead of 3D convolutions.

    Latency: It can evaluate hundreds of grasp candidates in milliseconds, making it highly suitable to run alongside SLAM if you keep the candidate sample size low.

- **2. [GPD](https://github.com/atenpas/gpd) (Grasp Pose Detection by ten Pas)**

While slightly older, the classic GPD framework remains a staple for resource-constrained robotics.

    How it works: It uses classical geometry (surface normals, principal curvature) on the point cloud to find antipodal grasp candidates. It then projects the local point cloud into 3 images (depth, surface normals, etc.) and uses a tiny, standard 2D CNN to classify the grasp quality.

    Why it fits the Orin 4GB: It is highly tunable. You can strictly cap the maximum number of samples (e.g., limit it to 50 candidates) to guarantee a fixed, low latency and memory footprint. The 2D CNN evaluator is extremely small compared to modern 3D networks.

    Trade-off: The geometric sampling relies heavily on the CPU. You will need to carefully manage thread priorities so it doesn't starve your LOAM/V-SLAM node of CPU cycles.

- **3. Edge-Oriented Semantic-to-Point Networks (e.g., KRGGM + LPCGN)**

Recent literature focusing on Edge AI (like models deployed on RISC-V or Jetson architectures) uses a hybrid approach to save memory.

    How it works: Instead of feeding the whole point cloud into a 3D network, these frameworks use a lightweight 2D network (like a pruned ResNet) on the aligned RGB/Depth image to generate a "grasp heat map." The system then crops out a tiny subset of the 3D point cloud corresponding only to the hottest region, feeding just that handful of points into a Local Point-Cloud Grasp Network (LPCGN) for the final 6DoF pose.

    Why it fits the Orin 4GB: By filtering the spatial data heavily in 2D before doing any 3D math, the memory footprint and latency drop by up to 75% compared to full-scene 3D networks.

**[Contact-GraspNet](https://github.com/NVlabs/contact_graspnet)**

**Key notes**: 
- Mandatory TensorRT Compilation: Do not run these models in native PyTorch. The PyTorch CUDA context alone will consume ~1GB of RAM. Export the grasp model to ONNX, and compile it to an FP16 TensorRT engine. This will drastically reduce memory overhead and latency.    
- Aggressive Downsampling: Before the point cloud touches the grasp pipeline, pass it through a VoxelGrid filter. If LOAM is already maintaining a downsampled map, tap into that specific ROS topic rather than the raw LiDAR/camera feed.
- ROS Node Lifecycle Management: Do not run the grasp network continuously. Use ROS2 Lifecycle nodes (or standard ROS action servers) to keep the grasp model dormant in memory. When the robot approaches the target, pause the active SLAM mapping thread (switch to localization-only if possible) to free up compute, trigger the grasp inference, and then resume normal SLAM operation.
### 5. Motion Planning and Kinematic Feasibility
Two things must be taken into account:

- **IK (Inverse Kinematics):** You must check if the robot's arms can reach those poses without hitting the torso or the object itself.

- **Balance (CoM):** For a humanoid, lifting a large object shifts the Center of Mass (CoM) forward. Your pipeline must include a Whole-Body Controller that adjusts the robot’s "lean" or "stance" to prevent it from tipping over as it lifts.

Maybe estimate the object's mass based on its class (cup, tire, or other type) and its size. Estimate the wrench/inertia.

Use impedance control.

## Commercial Solutions

### ISAAC Visua SLAM and Navigation with nav2
Visual SLAM based on a depth camera + mask for obstacle avoidance.      
Outputs a 2D costmap for navigation, and the 3D map + mask.     
See:        
https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_nvblox

### BHS Robotics
BHS Robotics vision-based system for depalletization tasks.     
It integrates an AI powered vision camera mounted above
the pallet workspace. The camera is equipped with high resolution optics to capture images
continuously of the pallets from above. The images are then processed by a machine learning
model trained to identify each individual pickable item, regardless of shape or material. The
algorithm determines pick positions and orientations, allowing the robot to dynamically plan
its motion paths. The systems software platform calculates the most efficient sequence of picks
and placements, optimising for both speed and stability. 

### Plus One Robotics PickOne
PickOne is another vision-based Depalletization system (for robotic arm), [link](https://www.plusonerobotics.com/pick-one).        
The PickOne Perception System identifies the pick points of parcels in an accumulation chute and sends the points to your robot. The robot arm picks and places each parcel onto an outbound conveyor.     
PickOne verifies placement and addresses errors by issuing robot commands to reposition errant parcels. PickOne applications include induction, decanting, packing, order consolidation, cycle counting, and mixed depalletizing.


## Tools to Use
### C++ or Python?
There are two options for preprocessing: 
- C++ PCL: seamless ROS2 conversion (`pcl_conversion`) but less suitable for latest AI models.      
- Python Open3D: optimized performance for 3D Machine Learning but manual conversion (`ros2_numpy`).    

Summary:
| Feature | **PCL (Point Cloud Library)** | **Open3D** |
| :--- | :--- | :--- |
| **Language** | Native C++ (Python bindings are buggy/outdated). | Native Python & C++ (Excellent Python API). |
| **ROS 2 Integration** | Seamless via `pcl_conversions`. | Requires manual conversion (NumPy). |
| **Performance** | Faster for low-level pipeline operations. | Highly optimized for 3D Machine Learning. |
| **Grasp Synthesis** | Great for traditional geometric methods. | Better for modern AI-based grasping (PyTorch/TF). |
| **Ease of Use** | High learning curve (Heavy templates). | Very "Pythonic" and easy to prototype. |

### 3D Machine Learning Model


### Helper Repositories

Depth x Object detection (estimate each object depth):

**YOLOv5-based:**        
https://github.com/Paulraj916/RealSense-Depth-Sensing-Object-Detection-with-YOLOv5

**Intel Solution:**         
Intel have a RealSense Python tutorial on Jupyter Notebook called distance_to_object that aligns RGB and depth data and then makes use of MobileNet-SSD to recognize and localize an object and display the distance to it. 
https://github.com/realsenseai/librealsense/blob/jupyter/notebooks/distance_to_object.ipynb                 

Tensorflow:
https://github.com/realsenseai/librealsense/tree/master/wrappers/tensorflow     



## Remarks
Being a one-shot neural network architecture made for use in video feed object detection makes it ideal
for usage in a quality control environment. This architecture makes use of a three part system
consisting of the backbone, the neck and the head [Joc20 , Ulta]. The backbone is the main part
of the neural network containing the convolutional layers, the neck of connects the backbone of
the network to the head by making use of Spatial Pyramid Pooling - Fast (SPPF) [HZRS15] and
Path Aggregation Network (PAN) [LQQ+18] to remove the fixed size needed by images and object
instance segmentation respectively. Finally, the head is the part responsible for the final predictions
given by the model.
To detect specifically the coloured cubes that were used for these experime

