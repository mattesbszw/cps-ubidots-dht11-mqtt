import paho.mqtt.client as mqtt

BROKER = "industrial.api.ubidots.com"
PORT = 1883
TOPIC = "/v1.6/devices/esp32/#"
MQTT_USER = "INSERT_YOUR_UBIDOTS_TOKEN_HERE"
QOS = 2

def on_connect(client, userdata, flags, reason_code, properties):
    print(f"Verbunden mit MQTT-Broker: {reason_code}")
    client.subscribe(TOPIC, QOS)


def on_message(client, userdata, msg):
    payload_empfangen = msg.payload.decode("utf-8")
    qos_empfangen = msg.qos
    print(f"{msg.topic}: {payload_empfangen} mit QoS {qos_empfangen}")


client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, )

client.on_connect = on_connect
client.on_message = on_message

client.username_pw_set(MQTT_USER, "")
client.connect(BROKER, PORT, 60)

print(f"Warte auf Nachrichten auf '{TOPIC}' ...")
client.loop_forever()