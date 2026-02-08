#include <Wire.h>

struct MPUData {
  int16_t AcX, AcY, AcZ, GyX, GyY, GyZ;
};

const int MPU = 0x68;

float yawAngle = 0;           
unsigned long lastTime = 0;   
float gyroZOffset = 0;        

const float GYRO_SCALE = 131.0;    // ±250°/s
const float ACCEL_SCALE = 16384.0; // ±2g

void setup() {
  Serial.begin(115200);
  Wire.begin();
  
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0);     
  Wire.endTransmission(true);
  
  delay(100);
  
  calibrateGyro();
  
  lastTime = millis();
  
  // CABEÇALHO PARA SERIAL PLOTTER
  Serial.println("Accel_X(g),Accel_Y(g),Accel_Z(g),Gyro_X(°/s),Gyro_Y(°/s),Gyro_Z(°/s),Yaw_Angle(°)");
  
  Serial.println("Sistema pronto! Valores sendo enviados para Serial Plotter...");
}

void loop() {
  MPUData data = readMPUData();
  
  unsigned long currentTime = millis();
  float deltaTime = (currentTime - lastTime) / 1000.0;  
  lastTime = currentTime;
  
  // Converter acelerômetro para g
  float accelX_g = data.AcX / ACCEL_SCALE;
  float accelY_g = data.AcY / ACCEL_SCALE;
  float accelZ_g = data.AcZ / ACCEL_SCALE;
  
  // Converter giroscópio para °/s
  float gyroX_dps = data.GyX / GYRO_SCALE;
  float gyroY_dps = data.GyY / GYRO_SCALE;
  float gyroZ_dps = data.GyZ / GYRO_SCALE;
  
  // Aplicar offset ao giroscópio Z
  gyroZ_dps -= gyroZOffset;
  
  // Ignorar o ruido do giroscópio Z
  if (abs(gyroZ_dps) < 0.5) {
    gyroZ_dps = 0;
  }
  
  // Calcular Yaw (integração do giroscópio Z)
  yawAngle += gyroZ_dps * deltaTime;
  
  if (yawAngle > 180) yawAngle -= 360;
  if (yawAngle < -180) yawAngle += 360;

  float normalizedYaw = yawAngle / 180.0;
  normalizedYaw = constrain(normalizedYaw, -1.0, 1.0);
  
  // SAÍDA PARA SERIAL PLOTTER - Valores separados por vírgula
  Serial.print(accelX_g, 3); Serial.print(",");
  Serial.print(accelY_g, 3); Serial.print(",");
  Serial.print(accelZ_g, 3); Serial.print(",");
  Serial.print(gyroX_dps, 2); Serial.print(",");
  Serial.print(gyroY_dps, 2); Serial.print(",");
  Serial.print(gyroZ_dps, 2); Serial.print(",");
  // Serial.println(yawAngle, 2); // -180º a 180º
  Serial.println(normalizedYaw, 2); // -1 a 1 (acompanhar os valores brutos dos demais sensores)
  
  delay(20);
}

MPUData readMPUData() {
  MPUData data;
  
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, 14, true);
  
  // Ler acelerômetro
  data.AcX = Wire.read() << 8 | Wire.read();
  data.AcY = Wire.read() << 8 | Wire.read();
  data.AcZ = Wire.read() << 8 | Wire.read();
  
  // Pular temperatura
  Wire.read(); Wire.read();
  
  // Ler giroscópio
  data.GyX = Wire.read() << 8 | Wire.read();
  data.GyY = Wire.read() << 8 | Wire.read();
  data.GyZ = Wire.read() << 8 | Wire.read();
  
  return data;
}

void calibrateGyro() {
  Serial.println("Calibrando giroscópio...");
  Serial.println("NÃO MEXA O SENSOR POR 3 SEGUNDOS!");
  delay(3000);
  
  float sumGyroZ = 0;
  int calibrationSamples = 200;
  
  for (int i = 0; i < calibrationSamples; i++) {
    Wire.beginTransmission(MPU);
    Wire.write(0x47);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU, 2, true);
    
    int16_t GyZ = Wire.read() << 8 | Wire.read();
    sumGyroZ += GyZ / GYRO_SCALE;
    delay(5);
  }
  
  gyroZOffset = sumGyroZ / calibrationSamples;
  
  Serial.print("Offset do giroscópio Z: ");
  Serial.print(gyroZOffset, 4);
  Serial.println(" °/s");
  Serial.println("Calibração concluída!");
}