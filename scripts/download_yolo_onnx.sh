#!/bin/bash
set -e

mkdir -p models

echo "Downloading YOLOv5n ONNX model..."
# Using Ultralytics YOLOv5 release asset
wget -c https://github.com/ultralytics/yolov5/releases/download/v7.0/yolov5n.onnx -O models/yolov5n.onnx

echo "Done. Model saved to models/yolov5n.onnx"
