import cv2
import numpy as np
from tensorflow.keras.models import load_model
import io
import sys
import os

import matplotlib.pyplot
import cv2
import time
import math
import tqdm
import mlflow
import numpy as np
from pathlib import Path
import matplotlib
import tensorflow as tf
import tensorflow.keras.backend as K
import onnx
import onnxruntime
from hydra.core.hydra_config import HydraConfig

sys.path.append("G:/내 드라이브/DeepLearning/stm32ai-modelzoo/object_detection/src/utils")
sys.path.append("G:/내 드라이브/DeepLearning/stm32ai-modelzoo/object_detection/src/postprocessing")

from models_utils import get_model_name_and_its_input_shape
from postprocess import postprocess_predictions
from tiny_yolo_v2_postprocess import tiny_yolo_v2_decode, tiny_yolo_v2_nms



model_path = 'C:/Users/82104/Desktop/best_model_0807.h5'
model_type = 'tiny_yolo_v2' # 모델 이름
class_names = ['strawberry'] 
num_classes = len(class_names)
if model_type in ['st_yolo_lc_v1','tiny_yolo_v2']:
    anchors = [(0.242468, 0.57707384), (1.87446, 4.4612148), (3.33843, 7.9454634), (7.88282, 18.7611), (9.77052, 23.25383)]
    anchors = np.array(anchors).reshape(-1, 2)

_, input_shape = get_model_name_and_its_input_shape(model_path)

# Keras model
if Path(model_path).suffix == '.h5':
    best_model = tf.keras.models.load_model(model_path)
# TFlite model
elif Path(model_path).suffix == '.tflite':
    interpreter_quant = tf.lite.Interpreter(model_path=model_path)
    interpreter_quant.allocate_tensors()
    input_details = interpreter_quant.get_input_details()[0]
    outputs_details = interpreter_quant.get_output_details()
    input_index_quant = interpreter_quant.get_input_details()[0]["index"]
elif Path(model_path).suffix == '.onnx':
    input_shape = input_shape[1:]
    sess = onnxruntime.InferenceSession(model_path)
    inputs  = sess.get_inputs()
    outputs = sess.get_outputs()

interpolation = 'nearest'
if interpolation == 'bilinear':
    interpolation_type = cv2.INTER_LINEAR
elif interpolation == 'nearest':
    interpolation_type = cv2.INTER_NEAREST

# 웹캠 열기
cap = cv2.VideoCapture(0)

while True:

    ret, image = cap.read()

    if len(image.shape) != 3:
        image = cv2.cvtColor(image, cv2.COLOR_GRAY2BGR)

    image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    height, width, _ = image.shape
    resized_image = cv2.resize(image, (int(input_shape[0]), int(input_shape[0])), interpolation=interpolation_type)
    image_data = resized_image * (1/127.5) + (-1)
    input_image_shape = [height, width]

    if Path(model_path).suffix == '.tflite':
        image_processed = (image_data / input_details['quantization'][0]) + input_details['quantization'][1]
        image_processed = np.clip(np.round(image_processed), np.iinfo(input_details['dtype']).min, np.iinfo(input_details['dtype']).max)
        image_processed = image_processed.astype(input_details['dtype'])
        image_data = image_processed

    image_processed = np.expand_dims(image_data, 0)

    if Path(model_path).suffix == '.h5':
        predictions = best_model.predict_on_batch(image_processed)

    if Path(model_path).suffix == '.tflite':
        interpreter_quant.set_tensor(input_index_quant, image_processed)
        interpreter_quant.invoke()
        predictions = [interpreter_quant.get_tensor(outputs_details[j]["index"]) for j in range(len(outputs_details))]
    elif Path(model_path).suffix == '.onnx':
        image_processed = np.transpose(image_processed,[0,3,1,2])
        predictions = sess.run([o.name for o in outputs], {inputs[0].name: image_processed.astype('float32')})

    if model_type in ['st_ssd_mobilenet_v1','ssd_mobilenet_v2_fpnlite']:
        preds_decoded = postprocess_predictions(predictions=predictions, image_size = [width,height], nms_thresh = 0.5, confidence_thresh = 0.6)
        for c in preds_decoded:
            for bb in preds_decoded[c]:
                bbox_thick = int(0.6 * (height + width) / 600)
                x1 = int(bb[1])
                y1 = int(bb[2])
                x2 = int(bb[3])
                y2 = int(bb[4])
                cv2.rectangle(image,(x1,y1), (x2, y2),(0,255,0),2)
                cv2.putText(image, '{}-{:.2f}'.format(class_names[c-1],bb[0]), (x1,y1-2), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), bbox_thick//2, lineType=cv2.LINE_AA)

    elif model_type in ['st_yolo_lc_v1','tiny_yolo_v2']:
        if Path(model_path).suffix == '.h5':
            predictions_tensor = K.constant(predictions)
        elif Path(model_path).suffix in ['.tflite','.onnx']:
            predictions_tensor = K.constant(predictions[0])
        
        predictions_output_shape = K.shape(predictions_tensor)
        input_tensor_shape = K.cast(predictions_output_shape[1:3] * 2, K.dtype(predictions_tensor)) # postprocessing stride 값 = 2
        preds_decoded = tiny_yolo_v2_decode(predictions_tensor, anchors, num_classes, input_tensor_shape, calc_loss=False)
        boxes, scores, classes, my_boxes = tiny_yolo_v2_nms(yolo_outputs = preds_decoded,
                                                            image_shape = input_image_shape,
                                                            max_boxes=50,
                                                            score_threshold=float(0.6),
                                                            iou_threshold=float(0.5),
                                                            classes_ids=list(range(0, num_classes)))
        classes = classes.numpy()
        scores = scores.numpy()
        my_boxes = my_boxes.numpy()
        bbox_thick = int(0.6 * (height + width) / 600)
        for i, c in reversed(list(enumerate(classes))):
            box = my_boxes[i]
            score = scores[i]
            bbox_mess = '{}-{:.2f}'.format(class_names[int(c)],score)
            yyy, xxx, hhh, www = box
            x = xxx*width
            y = yyy*height
            w = www*width
            h = hhh*height
            x1 = int(x-w/2)
            y1 = int(y-h/2)
            x2 = int(x+w/2)
            y2 = int(y+h/2)
            cv2.rectangle(image,(x1,y1), (x2, y2),(0,255,0),2)
            result = "{} {:.2} {:.6} {:.6} {:.6} {:.6}\n".format(int(c),score,xxx,yyy,www,hhh)
            print(result)
            cv2.rectangle(image,(x1,y1), (x2, y2),(0,255,0),2)
            cv2.putText(image, bbox_mess, (x1,y1-2), cv2.FONT_HERSHEY_SIMPLEX,1, (0, 255, 0), bbox_thick//2, lineType=cv2.LINE_AA)

    # 결과 출력
    image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    cv2.imshow('Object Detection', image)
        
        # 'q' 키를 누르면 종료
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# 웹캠 해제
cap.release()
cv2.destroyAllWindows()
