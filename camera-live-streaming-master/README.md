## Live Streaming with Flask and Open-CV
```python
pip install -r requirements.txt
```
### Run Server
```python
python app.py
```
#### Use Built-in Webcam of Laptop
##### Put Zero (O) in cv2.VideoCapture(0)
```python
cv2.VideoCapture(0)
```
#### Use Ip Camera/CCTV/RTSP Link
```python
cv2.VideoCapture('rtsp://camera.example.com:554/stream')
 ```
####  Example RTSP Link
```python
cv2.VideoCapture('rtsp://camera.example.com:554/stream')
```
#### Change Channel Number to Change the Camera
```python
cv2.VideoCapture('rtsp://camera.example.com:554/stream')
```
#### Display the resulting frame in browser
```python
cv2.imencode('.jpg', frame)[1].tobytes()                 
``` 
## Or this one

 ```python
net , buffer = cv2.imencode('.jpg', frame)
buffer.tobytes()              
```   

 ## Credit
 Learn More about Streaming with flask
 - https://blog.miguelgrinberg.com/post/video-streaming-with-flask
