#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>
#include <cv_bridge/cv_bridge.h>
#include <librealsense2/rs.hpp>
#include <librealsense2/rsutil.h>   // rs2_deproject_pixel_to_point
#include <opencv2/opencv.hpp>
#include <message_filters/subscriber.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <message_filters/synchronizer.h>

class BBoxPointCloudNode : public rclcpp::Node {
public:
    BBoxPointCloudNode() : Node("bbox_pointcloud_node") {
        // Declare parameters
        this->declare_parameter<std::string>("color_topic", "/camera/color/image_raw");
        this->declare_parameter<std::string>("depth_topic", "/camera/aligned_depth_to_color/image_raw");
        this->declare_parameter<std::string>("camera_info_topic", "/camera/aligned_depth_to_color/camera_info");
        this->declare_parameter<std::string>("pointcloud_topic", "bbox/pointcloud");

        this->declare_parameter<std::string>("object_detector", "dummy");  // Placeholder for your actual detector
        this->declare_parameter<double>("min_distance", 0.1);  // Minimum distance for pointcloud points
        this->declare_parameter<double>("max_distance", 4.0);  // Maximum distance for pointcloud points
        this->declare_parameter<double>("voxel_size", 0.02);   // Voxel size for downsampling (if needed)
        this->declare_parameter<int>("num_points", 10000);       // Maximum number of points in output cloud
        this->declare_parameter<bool>("use_color", true);     // Whether to include color in pointcloud
        this->declare_parameter<std::string>("depth_unit", "meters"); // Unit of depth values in depth images
        this->declare_parameter<bool>("dense_points", false);  // Placeholder for your actual detector
        // Get parameters
        std::string color_topic = this->get_parameter("color_topic").as_string();
        std::string depth_topic = this->get_parameter("depth_topic").as_string();
        std::string camera_info_topic = this->get_parameter("camera_info_topic").as_string();
        std::string pointcloud_topic = this->get_parameter("pointcloud_topic").as_string();
        std::string unit_param_str = this->get_parameter("depth_unit").as_string();
        // set depth_unit_ based on the parameter, default to 1.0f if unknown
        if (unit_map_.count(unit_param_str)) {
            depth_unit_ = unit_map_.at(unit_param_str);
        } else {
            RCLCPP_WARN(this->get_logger(), "Unknown unit '%s', using meters", unit_param_str.c_str());
            depth_unit_ = 1.0f;
        }
        // Other parameters can be directly assigned to member variables
        min_distance_ = this->get_parameter("min_distance").as_double();
        max_distance_ = this->get_parameter("max_distance").as_double();
        voxel_size_ = this->get_parameter("voxel_size").as_double();
        num_points_ = this->get_parameter("num_points").as_int();
        use_color_ = this->get_parameter("use_color").as_bool();
        dense_points_ = this->get_parameter("dense_points").as_bool();

        // Synchronized subscribers for aligned color + depth
        color_sub_.subscribe(this, color_topic);
        depth_sub_.subscribe(this, depth_topic);

        sync_ = std::make_shared<Sync>(SyncPolicy(10), color_sub_, depth_sub_);
        sync_->registerCallback(std::bind(&BBoxPointCloudNode::callback, this, std::placeholders::_1, std::placeholders::_2));

        // Camera intrinsics (only need once)
        camera_info_sub_ = this->create_subscription<sensor_msgs::msg::CameraInfo>(
            camera_info_topic, 1,
            [this](const sensor_msgs::msg::CameraInfo::SharedPtr msg) -> void {
                if (!intrinsics_ready_) {
                    loadIntrinsics(msg);
                    intrinsics_ready_ = true;
                }
            }
        );

        pc_pub_ = this->create_publisher<sensor_msgs::msg::PointCloud2>(pointcloud_topic, 10);
    }

private:
    double min_distance_;
    double max_distance_;
    double voxel_size_;
    int num_points_;
    bool use_color_;
    bool dense_points_{false};

    const std::unordered_map<std::string, float> unit_map_ = {
        {"meters", 1.0f},
        {"millimeters", 0.001f},
        {"centimeters", 0.01f}
    };

    void callback(
        const sensor_msgs::msg::Image::ConstSharedPtr& color_msg,
        const sensor_msgs::msg::Image::ConstSharedPtr& depth_msg)
    {
        if (!intrinsics_ready_) return;

        // ROS2 → cv::Mat
        cv::Mat color = cv_bridge::toCvCopy(color_msg, "bgr8")->image;
        // cv::Mat depth = cv_bridge::toCvCopy(depth_msg, "mono16")->image;
        cv::Mat depth = cv_bridge::toCvCopy(depth_msg, "32FC1")->image;

        depth *= depth_unit_;  // Apply scale factor based on depth unit
        
        cv::Rect bbox(0, 0, depth.cols, depth.rows);
        if (!dense_points_){
            // --- Your object detection goes here ---
            // Replace with your real detector output:
            int center_x = depth.cols / 2;
            int center_y = depth.rows / 2;
            bbox = cv::Rect(center_x - 100, center_y - 75, 200, 150);  // x, y, w, h in pixels
        }
        // Clamp bbox to image bounds (safety)
        bbox &= cv::Rect(0, 0, depth.cols, depth.rows);
        
        // display bbox on color image for debugging
        cv::rectangle(color, bbox, cv::Scalar(0, 255, 0), 2);
        cv::imshow("BBox", color);
        cv::waitKey(1);

        // Build pointcloud from bbox region
        auto pc_msg = buildPointCloud(depth, color, bbox, color_msg->header);
        pc_pub_->publish(*pc_msg);
    }

    sensor_msgs::msg::PointCloud2::SharedPtr buildPointCloud(
        const cv::Mat& depth,
        const cv::Mat& color,   // ← add color image
        const cv::Rect& bbox,
        const std_msgs::msg::Header& header)
    {
        auto cloud_msg = std::make_shared<sensor_msgs::msg::PointCloud2>();
        cloud_msg->header = header;
        cloud_msg->is_dense = false;

        std::vector<std::array<float, 6>> points;  // x, y, z, r, g, b
        points.reserve(bbox.width * bbox.height);

        for (int v = bbox.y; v < bbox.y + bbox.height; ++v) {
            for (int u = bbox.x; u < bbox.x + bbox.width; ++u) {
                float depth_m = depth.at<float>(v, u);
                bool is_depth_valid = depth_m < max_distance_ && depth_m > min_distance_;
                if (!is_depth_valid) continue;

                float pixel[2] = { (float)u, (float)v };
                float point[3];
                rs2_deproject_pixel_to_point(point, &intrinsics_, pixel, depth_m);

                // Sample color at same (u, v) — valid because depth is aligned to color
                cv::Vec3b bgr = color.at<cv::Vec3b>(v, u);
                // if (!bgr[0] && !bgr[1] && !bgr[2]) continue;  // Skip black pixels
                
                // Filter ground points (optional, based on your use case)
                if (point[1] >= 0.001) continue; 

                points.push_back({ point[0], point[1], point[2],
                                    (float)bgr[2],   // R
                                    (float)bgr[1],   // G
                                    (float)bgr[0] }  // B  (cv::Mat is BGR)
                );
            }
        }

        // Set XYZRGB fields
        sensor_msgs::PointCloud2Modifier modifier(*cloud_msg);
        modifier.setPointCloud2FieldsByString(2, "xyz", "rgb");  // xyz + rgb
        modifier.resize(points.size());

        sensor_msgs::PointCloud2Iterator<float>   it_x(*cloud_msg, "x");
        sensor_msgs::PointCloud2Iterator<float>   it_y(*cloud_msg, "y");
        sensor_msgs::PointCloud2Iterator<float>   it_z(*cloud_msg, "z");
        sensor_msgs::PointCloud2Iterator<uint8_t> it_r(*cloud_msg, "r");
        sensor_msgs::PointCloud2Iterator<uint8_t> it_g(*cloud_msg, "g");
        sensor_msgs::PointCloud2Iterator<uint8_t> it_b(*cloud_msg, "b");

        for (const auto& p : points) {
            *it_x = p[0]; *it_y = p[1]; *it_z = p[2];
            *it_r = (uint8_t)p[3];
            *it_g = (uint8_t)p[4];
            *it_b = (uint8_t)p[5];
            ++it_x; ++it_y; ++it_z;
            ++it_r; ++it_g; ++it_b;
        }

        cloud_msg->width  = points.size();
        cloud_msg->height = 1;

        return cloud_msg;
    }
    
    void loadIntrinsics(const sensor_msgs::msg::CameraInfo::SharedPtr& msg) {
        intrinsics_.width  = msg->width;
        intrinsics_.height = msg->height;
        intrinsics_.ppx    = msg->k[2];   // principal point x (cx)
        intrinsics_.ppy    = msg->k[5];   // principal point y (cy)
        intrinsics_.fx     = msg->k[0];   // focal length x
        intrinsics_.fy     = msg->k[4];   // focal length y
        intrinsics_.model  = RS2_DISTORTION_BROWN_CONRADY;
        intrinsics_.coeffs[0] = msg->d[0];
        intrinsics_.coeffs[1] = msg->d[1];
        intrinsics_.coeffs[2] = msg->d[2];
        intrinsics_.coeffs[3] = msg->d[3];
        intrinsics_.coeffs[4] = msg->d[4];
    }

    // Sync color + depth
    using SyncPolicy = message_filters::sync_policies::ApproximateTime<
        sensor_msgs::msg::Image, sensor_msgs::msg::Image>;
    using Sync = message_filters::Synchronizer<SyncPolicy>;

    message_filters::Subscriber<sensor_msgs::msg::Image> color_sub_;
    message_filters::Subscriber<sensor_msgs::msg::Image> depth_sub_;
    std::shared_ptr<Sync> sync_;

    rclcpp::Subscription<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_sub_;
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr pc_pub_;

    rs2_intrinsics intrinsics_;
    bool intrinsics_ready_ = false;
    float depth_unit_ = 1.0f;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<BBoxPointCloudNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}