#ifndef COV_GRANTER__ROS2__CONVERTER_NODE_HPP_
#define COV_GRANTER__ROS2__CONVERTER_NODE_HPP_

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "visibility.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"

namespace cov_granter::ros2
{

class PoseNode : public rclcpp::Node
{
  using PoseMsg = geometry_msgs::msg::PoseStamped;
  using PoseWithCovMsg = geometry_msgs::msg::PoseWithCovarianceStamped;

public:
  static constexpr auto kDefaultNodeName = "pose_cov_granter";

  COV_GRANTER__ROS2_PUBLIC
  inline PoseNode(const std::string & node_name,
    const std::string node_namespace,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions())
  : rclcpp::Node(node_name, node_namespace, options),
    cov_(),
    pose_with_cov_publisher_(this->create_pose_with_cov_publisher()),
    pose_subscription_(this->create_pose_subscription())
  {
    static const auto kCovMax = std::sqrt(std::sqrt(std::numeric_limits<double>::max())) * 0.5;
    static const auto kDefaultCovVec = std::vector<double>{ //
      0.01, 0.00, 0.00, 0.00, 0.00, 0.00, //
      0.00, 0.01, 0.00, 0.00, 0.00, 0.00, //
      0.00, 0.00, 0.01, 0.00, 0.00, 0.00, //
      0.00, 0.00, 0.00, kCovMax, 0.00, 0.00, //
      0.00, 0.00, 0.00, 0.00, kCovMax, 0.00, //
      0.00, 0.00, 0.00, 0.00, 0.00, kCovMax, //
    };
    auto cov_vec = this->declare_parameter<std::vector<double>>("covariance", kDefaultCovVec);

    if (cov_vec.size() != 36) {
      RCLCPP_ERROR(this->get_logger(), "Covariance vector size must be 36, using default.");
      cov_vec = kDefaultCovVec;
    }

    for (std::size_t i = 0; i < 36; ++i) {
      cov_[i] = cov_vec[i];
    }
  }

  COV_GRANTER__ROS2_PUBLIC
  explicit inline PoseNode(const std::string & node_name,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions())
  : PoseNode(node_name, "", options)
  {
  }

  COV_GRANTER__ROS2_PUBLIC
  explicit inline PoseNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions())
  : PoseNode(kDefaultNodeName, "", options)
  {
  }

  ~PoseNode() override
  {
  }
private:
  rclcpp::Publisher<PoseWithCovMsg>::SharedPtr create_pose_with_cov_publisher()
  {
    rclcpp::PublisherOptions publisher_options;
    publisher_options.qos_overriding_options = 
    {
      rclcpp::QosPolicyKind::Depth, rclcpp::QosPolicyKind::Durability,
      rclcpp::QosPolicyKind::History, rclcpp::QosPolicyKind::Reliability
    };
    return this->create_publisher<PoseWithCovMsg>("pose_with_cov", rclcpp::QoS(10), publisher_options);
  }

  rclcpp::Subscription<PoseMsg>::SharedPtr create_pose_subscription()
  {
    rclcpp::SubscriptionOptions subscription_options;
    subscription_options.qos_overriding_options = 
    {
      rclcpp::QosPolicyKind::Depth, rclcpp::QosPolicyKind::Durability,
      rclcpp::QosPolicyKind::History, rclcpp::QosPolicyKind::Reliability
    };
    return this->create_subscription<PoseMsg>(
      "pose", rclcpp::QoS(10),
      [this](PoseMsg::ConstSharedPtr msg){this->grant(std::move(msg));}, subscription_options);
  }

  void grant(PoseMsg::ConstSharedPtr pose_msg)
  {
    auto pose_with_cov_msg = std::make_unique<PoseWithCovMsg>();
    pose_with_cov_msg->header = pose_msg->header;
    pose_with_cov_msg->pose.pose = pose_msg->pose;
    pose_with_cov_msg->pose.covariance = cov_;
    pose_with_cov_publisher_->publish(std::move(pose_with_cov_msg));
  }

  // covariance
  std::array<double, 36> cov_;

  // donkey_fix publisher
  rclcpp::Publisher<PoseWithCovMsg>::SharedPtr pose_with_cov_publisher_;

  // donkey_gps subscription
  rclcpp::Subscription<PoseMsg>::SharedPtr pose_subscription_;
};

} // namespace cov_granter::ros2

#endif  // COV_GRANTER__ROS2__CONVERTER_NODE_HPP_
