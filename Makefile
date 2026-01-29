.PHONY: all build-local build-rpi format clean doc help

IP ?=

all: help

build-local:
	@echo "🚧 Building locally..."
	cd ros2_ws && colcon build --symlink-install

build-rpi:
	@echo "🐳 Building for RPi..."
	./docker/cross_compile.sh $(IP)

format:
	@echo "🎨 Formatting C++ (clang-format)..."
	find ros2_ws/src -name "*.cpp" -o -name "*.hpp" | xargs clang-format -i -style=file
	@echo "🐍 Formatting Python (black)..."
	black ros2_ws/src

clean:
	@echo "🧹 Cleaning up..."
	rm -rf ros2_ws/build/ ros2_ws/install/ ros2_ws/log/
	rm -rf ros2_ws/build_rpi/ ros2_ws/install_rpi/ ros2_ws/log_rpi/
	rm -rf doc/html doc/latex

doc:
	@echo "📚 Generating Doxygen documentation..."
	doxygen Doxyfile
	@echo "Done! Open doc/html/index.html in a browser to view."

help:
	@echo "Usage:"
	@echo "  make build-local   : Build the project for this machine"
	@echo "  make build-rpi IP=x: Cross-compile inside Docker and deploy to RPi IP"
	@echo "  make format        : Auto-format C++ files using clang-format"
	@echo "  make clean         : Remove all build artifacts"