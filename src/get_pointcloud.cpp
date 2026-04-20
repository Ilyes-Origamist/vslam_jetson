
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/image.hpp>

#include <librealsense2/rs.hpp>
#include <pcl_conversions/pcl_conversions.h>
#include <pcl/point_types.h>
#include <pcl/point_cloud.h>

#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

class PointCloudPublisher : public rclcpp::Node
{
public:
    PointCloudPublisher() : Node("pointcloud_publisher")
    {
        // publisher for the point cloud topic
        publisher_ = this->create_publisher<sensor_msgs::msg::PointCloud2>("pointcloud", 10);
        
        // subscriber to the color image topic
        subscription_ = this->create_subscription<sensor_msg::msg::Image>(
            "/camera/color/image_raw", 10, std::bind(&PointCloudPublisher::image_callback, this, std::placeholders::_1));
        // subscriber to the aligned depth image topic
        subscription_ = this->create_subscription<sensor_msg::msg::Image>(
            "/camera/aligned_depth_to_color/image_raw", 10, std::bind(&PointCloudPublisher::depth_image_callback, this, std::placeholders::_1));

        timer_ = this->create_wall_timer(std::chrono::milliseconds(100), std::bind(&PointCloudPublisher::publish_pointcloud, this));
        pipe_.start();
    }

private:
    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {   
        // Convert ROS image message to OpenCV format (for object detection or other processing)
        cv_image_ = cv_bridge::toCvShare(msg, "bgr8")->image;

    }

    void process_depth_image(const rs2::frame& frame)
    {
        // Process depth image to generate point cloud
        // This is where you would convert the depth image to a point cloud using the RealSense SDK
    }

    void depth_image_callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        // Convert ROS depth image message to OpenCV format
        cv_image_ = cv_bridge::toCvShare(msg, "16UC1")->image;

        // Convert depth image to rs::frame and process it to generate point cloud
        rs2::frame frame_ = rs2::frame(msg);
        // Process frame to generate point cloud
    }

    void publish_pointcloud()
    {
        // Publish point cloud
    }

    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
    rclcpp::TimerBase::SharedPtr timer_;
    rs2::pipeline pipe_;
    cv::Mat cv_image_;
    rs2::frame frame_;
}