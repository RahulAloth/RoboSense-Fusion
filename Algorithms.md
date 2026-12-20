1	Input	Sensor-agnostic Detection (range, azimuth, Doppler, SNR, time)	Which fields does your radar give?
2	Ego-motion and static/moving split	Compare each detection's Doppler with the value expected from ego velocity	Do you have wheel odometry or an IMU?
3	Quality filtering	SNR and range gates, simple ghost and multipath rejection	Needed for indoor metal and floors
4	Clustering	DBSCAN on position (optionally plus Doppler)	One centroid per object, or keep extent?
5	Association	Mahalanobis gate, then global nearest neighbour with Hungarian (JPDA later)	Gate size and cost function
6	State estimation	EKF with CV or CTRV, then IMM	Which motion models fit your robots and people?
7	Track management	M-of-N confirmation or Bayesian existence probability, plus coasting	Birth and death rules
8	Extent (optional)	Reference point and size estimate for camera or LiDAR boxes	Skip for radar-only at first
9	Selection and ranking	Frenet transform to the robot path, ranking by time-to-collision	What counts as relevant in a factory?
10	Output	Track list with covariance and existence score	Message format on ROS 2
