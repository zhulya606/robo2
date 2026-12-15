#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"

using namespace std::chrono_literals;

class Sender: public rclcpp::Node{
public:
  Sender():Node("sender_node_cpp"){
    RCLCPP_INFO(this->get_logger(), "发送节点已创建！");

    //下面是四个点，用于机器人的自动巡逻
    geometry_msgs::msg::PoseStamped p;
    p.header.frame_id = "map";
    p.header.stamp = this->now();
    p.pose.position.x = 2.03;
    p.pose.position.y = 1.10;
    p.pose.position.z = 0.0;
    p.pose.orientation.z = 0.0;
    p.pose.orientation.w = 1.0;
    goals_.push_back(p);

    p.header.frame_id = "map";
    p.header.stamp = this->now();
    p.pose.position.x = 2.55;
    p.pose.position.y = 0.50;
    p.pose.position.z = 0.0;
    p.pose.orientation.z = 0.0;
    p.pose.orientation.w = 1.0;
    goals_.push_back(p);
   
    p.header.frame_id = "map";
    p.header.stamp = this->now();
    p.pose.position.x = 2.03;
    p.pose.position.y = -0.10;
    p.pose.position.z = 0.0;
    p.pose.orientation.z = 0.0;
    p.pose.orientation.w = 1.0;
    goals_.push_back(p);

    p.header.frame_id = "map";
    p.header.stamp = this->now();
    p.pose.position.x = 1.50;
    p.pose.position.y = 0.50;
    p.pose.position.z = 0.0;
    p.pose.orientation.z = 0.0;
    p.pose.orientation.w = 1.0;
    goals_.push_back(p);

    
    publisher_ = this->create_publisher<geometry_msgs::msg::PoseStamped>("goal_pose", 10);
    timer_ = this->create_wall_timer(12s,std::bind(&Sender::on_timer, this));
  }


private:
  void on_timer(){
    publisher_ ->publish(goals_[index_]);
    index_++;
    if(index_ >= goals_.size()){index_ = 0;};
  }  

  
  std::vector<geometry_msgs::msg::PoseStamped> goals_;
  size_t index_ = 0;    
  rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};


int main(int argc, char ** argv)
{
 
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Sender>());
  rclcpp::shutdown();


}
