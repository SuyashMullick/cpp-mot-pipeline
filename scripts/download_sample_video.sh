#!/bin/bash
set -e

mkdir -p assets
echo "Please place a sample video in assets/video.mp4"
echo "Example: wget https://github.com/intel-iot-devkit/sample-videos/raw/master/person-bicycle-car-detection.mp4 -O assets/video.mp4"

# Download a small public domain sample if possible
wget -c https://github.com/intel-iot-devkit/sample-videos/raw/master/person-bicycle-car-detection.mp4 -O assets/video.mp4 || echo "Failed to download sample, please provide one manually."
