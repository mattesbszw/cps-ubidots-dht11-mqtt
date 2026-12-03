#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Client.h>
#include <MQTT.h>

class UbidotsMQTTClient {
public:
    UbidotsMQTTClient(Client& client, uint16_t port, const char* token)
        : _client(client), _mqttClient(2048), _port(port), _token(token), _valueCount(0), _debug(false) {
        _mqttClient.begin(HOST, _port, _client);
        _mqttClient.setKeepAlive(15);
    }

    void setDebug(bool enabled) {
        _debug = enabled;
    }

    bool add(const char* name, double value) {
        if (name == nullptr) {
            return false;
        }

        if (_valueCount >= MAX_VALUES) {
            if (_debug) {
                Serial.println("Ubidots: value buffer full");
            }
            return false;
        }

        _values[_valueCount].name = name;
        _values[_valueCount].value = value;
        ++_valueCount;

        return true;
    }

    bool send(const char* deviceLabel) {
        if (deviceLabel == nullptr) {
            return false;
        }

        if (_valueCount == 0) {
            if (_debug) {
                Serial.println("Ubidots: no values to send");
            }
            return false;
        }

        if (_debug) {
            Serial.print("Ubidots: connecting to ");
            Serial.print(HOST);
            Serial.print(":");
            Serial.println(_port);
        }

        while (!_mqttClient.connected()) {
            if (_mqttClient.connect(_token, _token, "")) {
                if (_debug) {
                    Serial.println("Ubidots: mqtt connect successful.");
                }
            } else {
                if (_debug) {
                    Serial.print("Ubidots: mqtt connect failed, error = ");
                    Serial.println(_mqttClient.lastError());
                    Serial.print("Ubidots: return code = ");
                    Serial.println(_mqttClient.returnCode());
                    Serial.println("Ubidots: retrying ...");
                }
                delay(1000);
            }
        }

        const String payload = buildPayload();
        const bool success = sendRequest(deviceLabel, payload);

        if (success) {
            _valueCount = 0;
        }

        return success;
    }

private:
    static constexpr size_t MAX_VALUES = 10;
    static constexpr const char* HOST = "industrial.api.ubidots.com";

    struct Value {
        const char* name;
        double value;
    };

    Client& _client;
    MQTTClient _mqttClient;
    uint16_t _port;
    const char* _token;

    Value _values[MAX_VALUES];
    size_t _valueCount;
    bool _debug;

    String buildPayload() const {
        JsonDocument doc;

        for (size_t i = 0; i < _valueCount; ++i) {
            doc[_values[i].name] = _values[i].value;
        }

        String payload;
        serializeJson(doc, payload);
        return payload;
    }

    bool sendRequest(const char* deviceLabel, const String& payload) {
        String topic = String("/v1.6/devices/") + deviceLabel;
        return _mqttClient.publish(topic.c_str(), payload.c_str(), false, 0);
    }
};
