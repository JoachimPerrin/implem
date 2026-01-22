demo: 
	g++ demo_get_imu.cpp -o demo_imu.exe
	g++ demo_set_motor.cpp -o demo_motor.exe

run:
	./demo_motor.exe 0.5 && ./demo_imu.exe

clean: 
	rm demo_motor.exe demo_imu.exe

docker:
	docker run -it --rm -v /home/joachimperrin/implem/ros2_ws:/ros2_ws rpi-dev:latest

forward:
	scp -r install/ jopi@172.20.10.3:/home/jopi/ros2_ws