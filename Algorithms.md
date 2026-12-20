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


Pipeline
point cloud (per frame)
  → 1. Pre-filter (SNR, range, FOV)
  → 2. Ego-motion estimate (radar-only, plus odometry if you have it)
  → 3. Stationary / moving classification (per point)
  → 4a. Static branch: occupancy grid + free space
  → 4b. Moving branch: clustering → association → tracks
  → 5. Outputs: free-space map, static obstacles, moving tracks
1. Pre-filter

Drop points below an SNR threshold or outside the usable range and FOV. Keep the thresholds as parameters, because you'll tune them on your own radar data.

2. Ego-motion

A stationary point at azimuth θ shows a Doppler of v_d ≈ −(v_x cos θ + v_y sin θ). Most points in a scene are static, so you can fit (v_x, v_y) from the Doppler values with RANSAC or robust least squares. This is a well-known, public technique, and it gives you ego velocity even without wheel odometry. If your robot has odometry or an IMU, use it as the prior or to cross-check. If the sensor is not at the robot's centre, add the yaw-rate lever-arm term.

3. Stationary vs moving

For each point, compute the residual between its measured Doppler and the Doppler predicted for a static point:

small residual: stationary
large residual: moving

The threshold should grow with the Doppler noise, and you'll need a separate rule for the near-zero speed case. Add a short temporal vote over a few frames so single noisy points don't flip. Points that are ambiguous (near the zero-Doppler line, or at grazing angles) get "unknown". Don't force a guess.

4a. Static branch: occupancy and free space
Keep a 2D grid in the world frame, using ego-motion to place each frame.
Occupied: cells at static detections get raised (log-odds update).
Free: cells along the ray from the sensor up to the first detection get lowered.
Apply decay over time so old information fades.

One caveat: radar is sparse, and no return does not always mean free space. Reflectivity, angle and multipath can hide real obstacles, so treat free space as "probably free", with a confidence value, and let it grow slowly over several frames. If you later add LiDAR or a camera, they fix this weakness, which is one reason your RoboSense-Fusion design is a good fit.

4b. Moving branch: tracks

Only moving points (and optionally persistent unknowns) go to the tracker:

DBSCAN clustering → one centroid per object.
Gated association (Mahalanobis, Hungarian).
EKF with a CV or CTRV model, as in the code I wrote earlier.
Track birth and death with an existence score.

Static objects don't need tracks. They live in the grid, and you can extract them as obstacle clusters when needed.

5. Outputs
free-space grid (with confidence)
static obstacle list
moving tracks (position, velocity, covariance, existence score)
What to decide first
Does the robot have odometry, or is radar-only ego-motion needed?
Is the sensor mounted fixed and forward-facing, or does it rotate?
What are the typical speeds of the robot and of the people or vehicles around it?

I suggest this build order on the PC:

A synthetic point-cloud generator with static walls, moving objects, noise and ghost points.
Ego-motion and stationary/moving classification, tested on that data.
Occupancy and free space.
Clustering and tracking.
Replay on a real dataset or your own radar log.

