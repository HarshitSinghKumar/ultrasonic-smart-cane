int trigpin1 = 5;
int echopin1 = 6;

int trigpin2 = 9;
int echopin2 = 10;

int trigpin3 = 3;
int echopin3 = 11;

int BUZZpin = A0;

float getDistance(int trigpin, int echopin)
{
  digitalWrite(trigpin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigpin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigpin, LOW);

  long duration = pulseIn(echopin, HIGH, 30000);

  if (duration == 0)
    return 999;

  return duration * 0.0343 / 2.0;
}

void setFreq(int amp, int delay1)
{
  analogWrite(BUZZpin, amp);
  delay(delay1);

  analogWrite(BUZZpin, 0);
  delay(delay1);
}

void getDirection(float distanceF, float distanceR, float distanceL, int amp, int dly)
{
  float nearest = min(min(distanceF, distanceR), distanceL);

  if (nearest == distanceF)
  {
    setFreq(amp, dly);
  }
  else if (nearest == distanceL)
  {
    setFreq(amp, dly);
    delay(100);
    setFreq(amp, dly);
  }
  else
  {
    setFreq(amp, dly);
    delay(100);
    setFreq(amp, dly);
    delay(100);
    setFreq(amp, dly);
  }
}

void setup()
{
  Serial.begin(9600);

  pinMode(trigpin1, OUTPUT);
  pinMode(echopin1, INPUT);

  pinMode(trigpin2, OUTPUT);
  pinMode(echopin2, INPUT);

  pinMode(trigpin3, OUTPUT);
  pinMode(echopin3, INPUT);

  pinMode(BUZZpin, OUTPUT);

  analogWrite(BUZZpin, 0);
}

void loop()
{
  float distanceF = getDistance(trigpin1, echopin1);
  float distanceR = getDistance(trigpin2, echopin2);
  float distanceL = getDistance(trigpin3, echopin3);

  float nearestDistance =
      min(min(distanceF, distanceR), distanceL);

  Serial.print("Front: ");
  Serial.print(distanceF);

  Serial.print(" Right: ");
  Serial.print(distanceR);

  Serial.print(" Left: ");
  Serial.print(distanceL);

  Serial.print(" Nearest: ");
  Serial.println(nearestDistance);

  if (nearestDistance <= 300)
  {
    if (nearestDistance <= 50)
    {
      getDirection(distanceF, distanceR, distanceL, 255, 50);
    }
    else if (nearestDistance <= 100)
    {
      getDirection(distanceF, distanceR, distanceL, 230, 100);
    }
    else if (nearestDistance <= 150)
    {
      getDirection(distanceF, distanceR, distanceL, 205, 150);
    }
    else if (nearestDistance <= 200)
    {
      getDirection(distanceF, distanceR, distanceL, 180, 250);
    }
    else if (nearestDistance <= 250)
    {
      getDirection(distanceF, distanceR, distanceL, 155, 350);
    }
    else
    {
      getDirection(distanceF, distanceR, distanceL, 130, 450);
    }
  }
  else
  {
    analogWrite(BUZZpin, 0);
  }
}
