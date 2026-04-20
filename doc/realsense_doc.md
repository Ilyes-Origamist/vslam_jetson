

Projection of streams
https://github.com/realsenseai/librealsense/wiki/Projection-in-RealSense-SDK-2.0

Point Cloud from depth and color image
Example (RealSense library):
https://github.com/realsenseai/librealsense/tree/master/examples/pointcloud
Example with PCL:
https://github.com/realsenseai/librealsense/tree/master/wrappers/pcl


## Frame Alignment

Usually when dealing with color and depth images, mapping each pixel from one image to the other is desired. The SDK offers a processing block for aligning the image to one another, producing a set of frames that share the same resolution and allow for easy mapping of pixels.

Using C++:
```cpp
rs2::align align(RS2_STREAM_COLOR);
auto aligned_frames = align.process(depth_and_color_frameset);
rs2::video_frame color_frame = aligned_frames.first(RS2_STREAM_COLOR);
rs2::depth_frame aligned_depth_frame = aligned_frames.get_depth_frame();
```


## The D400 Series
1. Left and right infrared images are rectified by default (Y16 format is not)

* The two infrared streams have identical intrinsics
* The two infrared streams have no distortion
* There is no rotation between left and right infrared images (identity matrix)
* There is translation on only one axis between left and right infrared images (`translation[1]` and `translation[2]` are zero)

Therefore, the y component of pixel coordinates can be used interchangeably between these two streams

2. Stereo disparity is related to depth via an inverse linear relationship, and the distance of a point which registers a disparity of 1 can be queried via `1 / rs2_get_depth_scale(...)`. The following shows how to retrieve the depth of a pixel in meters:
```cpp
const float scale = rs2_get_depth_scale(sensor, NULL);
const uint16_t * image = (const uint16_t *)rs2_get_frame_data(frame, NULL);
float depth_in_meters = 1 / (scale * image[pixel_index]);
```
Unlike `RS2_FORMAT_Z16`, a disparity value of zero is meaningful. A stereo match with zero disparity will occur for objects "at infinity", objects which are so far away that the parallax between the two imagers is negligible. By contrast, there is a maximum possible disparity.       
Disparity is currently only available on the D400. Controlling disparity can be modified using the `advanced_mode` controls.



Main processing happens in `base_realsense_node.cpp` in the `frame_callback` function, lines 567 - 717.

1. Get color frame, depth frame and the two infrared frames.
2. Apply all enabled filters (see `setupFilters()` ,lines 225-267).
In order:
>`decimation_filter, hdr_merge, sequence_id_filter, disparity_transform, spatial_filter, temporal_filter, hole_filling_filter, disparity_transform, rotation_filter`
3. Apply PointCloud filter (if enabled) before applying Align-depth as it requires original depth image not aligned-depth image.
> `PointcloudFilter (_pc_filter)`
4. Align depth to color image:
> `AlignDepthFilter (_align_depth_filter)`
5. Apply Colorizer filter after applying Align-Depth to get colorized aligned depth image.
>`rs2::colorizer (_colorizer_filter)`



`FillImuData_LinearInterpolation`