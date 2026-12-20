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

Prompt: 
You are helping me build RoboSense-Fusion: a modern C++17 / ROS 2 perception
engine (LiDAR, camera, radar, IMU) for a mobile robot, prototyped on a PC with
the nuScenes dataset and later portable to Jetson / DRIVE Orin.

GROUND RULES
- Clean-room project. Use only public, textbook methods (Kalman/EKF, CTRV,
  DBSCAN/Euclidean clustering, RANSAC ground fitting, Mahalanobis gating,
  Hungarian assignment, log-odds occupancy grids). Do not use or reproduce any
  proprietary or employer code, names, thresholds or calibration values.
- For each module, add a short design note (docs/design/<module>.md): purpose,
  inputs/outputs, public source of the method, parameters, test plan.
- Sensor-agnostic core: the tracking library has no ROS and no nuScenes
  dependency. ROS 2 nodes are thin wrappers. Only the dataset player knows
  about nuScenes.
- Eigen with fixed-size matrices in hot paths, no dynamic allocation in the
  per-frame loop, all tunables in YAML, unit tests (GoogleTest) for every
  core function, colcon build with warnings as errors.
- Work in phases. At the end of each phase: list what you built, how to run
  and test it, and what you assumed. Then STOP and wait for my approval.
  Never start the next phase on your own.
- Ask me before assuming anything that changes the architecture. State any
  other assumption in one line and continue.

TARGET
- Ubuntu 22.04 + ROS 2 Humble (tell me if another distro is better).
- Repo layout: rsf_core (pure C++ library), rsf_msgs, rsf_nodes (ROS 2),
  rsf_dataset_player (Python node), rsf_bringup (launch + YAML), docs/, tools/.

PHASES

Phase 0 - Setup
- Workspace, CMake/colcon, CI-style script that builds and runs tests,
  clang-format, README. Instructions to download nuScenes v1.0-mini and the
  CAN bus expansion into data/ (do not commit data).

Phase 1 - Dataset player (rsf_dataset_player)
- Python node using nuscenes-devkit that replays scenes in timestamp order.
- Publish /clock and use sim time everywhere.
- Publish: LiDAR as sensor_msgs/PointCloud2, each radar as PointCloud2 (x, y, z,
  velocity components, RCS or SNR fields as available), cameras as Image +
  CameraInfo, IMU/vehicle signals from the CAN bus as sensor_msgs/Imu and
  odometry, ego pose and sensor extrinsics via TF (map -> base_link -> sensors).
- Parameters: scene name, playback rate, loop, which sensors to publish.
- Also publish ground-truth boxes as a visualisation marker topic.
- Deliver an RViz config and a check script that prints topic rates and TF
  consistency. Stop for approval.

Phase 2 - Core types and utilities (rsf_core)
- Detection, Track, Box, TrackState, covariance helpers, angle wrapping,
  coordinate transforms, timestamps. Unit tests. Stop for approval.

Phase 3 - LiDAR front end
- Ego-motion compensation using the dataset pose (interface so that LiDAR
  odometry can replace it later), scan de-skew if feasible.
- Ground segmentation (RANSAC plane or zone-based), then non-ground points.
- Free space: polar free-space map and a 2D log-odds occupancy grid with
  ray casting, confidence, and treatment of unknown/shadow cells.
- Euclidean or range-image clustering, one cluster per object.
- Publish: ground points, non-ground points, free-space grid, clusters.
- Test on mini scenes, show results in RViz. Stop for approval.

Phase 4 - Tracking
- Box fitting per cluster (L-shape or min-area rectangle).
- Motion models: CV and CTRV behind a MotionModel interface; later IMM.
- MeasurementModel interface (h, Jacobian, R) so LiDAR, radar and camera plug in.
- Gating (Mahalanobis) + Hungarian association.
- Track management: birth, confirmation (M-of-N or existence probability),
  coasting, deletion.
- Reference point / extent handling for boxes.
- Output tracks with covariance and existence score. Stop for approval.

Phase 5 - Stationary vs moving
- Decide per track from ego-compensated velocity and its uncertainty over
  several frames, with an explicit "unknown" state.
- Add radar velocity (Doppler or velocity fields) as an extra measurement and
  as a cross-check, plus scan differencing on the occupancy grid.
- Report the effect of ego-pose error on the decision (use dataset pose vs
  my own IMU/odometry estimate). Stop for approval.

Phase 6 - Camera
- Project LiDAR clusters into images with the calibration, attach a class from
  a pretrained 2D detector or segmentation model (late fusion), and use it to
  confirm or reject tracks. Keep the model behind an interface. Stop for approval.

Phase 7 - Evaluation
- Script using the nuScenes devkit to compute tracking metrics (AMOTA/MOTA)
  and a stationary-vs-moving accuracy report against ground truth.
  Produce a results table and plots. Stop for approval.

Phase 8 - Portability
- Profile per-stage latency, remove avoidable allocations, list what is
  needed for Jetson / Orin (CUDA candidates, memory layout, determinism).
  Do not port yet; give me a plan.

START
Begin with Phase 0 only. First ask me up to 5 questions that you need
answered (ROS distro, Python/C++ split, GPU availability, nuScenes access,
visualisation preference), then proceed.


VISUALIZATION (applies to every phase)
- Each node publishes visualization topics alongside its data: this is part of
  "done" for every phase, not an extra.
- Keep it separate from the core: rsf_core has no visualization code. A
  rsf_viz package converts core outputs into ROS 2 messages.
- Use standard messages only (visualization_msgs/MarkerArray, nav_msgs/
  OccupancyGrid, sensor_msgs/PointCloud2 with colour/intensity fields,
  sensor_msgs/Image), so RViz2 works out of the box. Foxglove Studio should also
  work through foxglove_bridge.
- Provide one RViz config per phase in rsf_bringup/rviz/, plus one combined
  config (rsf_all.rviz) that loads everything.
- Required views:
  1. Raw sensors: LiDAR, radar (colour by velocity), camera images.
  2. Ground vs non-ground points (two colours).
  3. Free-space grid (free / occupied / unknown in distinct colours).
  4. Clusters and fitted boxes.
  5. Tracks: box, ID, velocity arrow, covariance ellipse, existence score,
     and a short history trail. Colour by state: stationary, moving, unknown.
  6. Ground-truth boxes in a different colour, so errors are visible.
  7. Camera overlay: projected LiDAR points and track boxes on the image,
     with class labels.
- Make every layer switchable with a launch argument or parameter, and keep
  per-frame cost low (publish only when someone subscribes).
- Add an offline report in Phase 7: matplotlib plots (trajectories, error vs
  time, confusion matrix for stationary/moving) saved to docs/results/.
- Add a "visualization check" to each phase's deliverables: a screenshot or
  short description of what I should see in RViz.

  
