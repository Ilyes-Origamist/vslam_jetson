┌─────────────────────┐
│   Capture frame     │  ← Initial exposure (possibly suboptimal)
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Object Detection   │  ← Get bounding box (YOLO, etc.)
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Set AE ROI =       │  ← Tell the camera to expose for that box
│  bounding box       │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Wait 2-5 frames    │  ← AE needs a few frames to converge !
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Segmentation       │  ← Now on a well-exposed image
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Deprojection →     │  ← Clean, dense point cloud on your object
│  3D Point Cloud     │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  PC Completion →    │  ← Filled Point Cloud (PCN, 3DSGrasp)
│  Filled Point Cloud │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Grasp Analysis →   │  ← Grasp commands. Methods: BiGraspFormer, Contact-GraspNet..etc.
│  Grasp 6DoF Pose +  |
|        Score        │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Motion Planning →  │  ← Generate path and check Kinematic Feasibility.
│  Feasible Path      │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Execute Joint      |
|    Commands →       │  ← Send commands to the motors
└─────────────────────┘
