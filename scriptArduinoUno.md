const int numPads = 2;

int pads[numPads] = {A0, A1}; // A0 = hi-hat | A1 = caixa

int leituraAtual[numPads];
int leituraAnterior[numPads];

unsigned long lastTriggerTime[numPads];

// CONFIGURAÇÃO POR PAD
int thresholdMin[numPads] = {20, 25};     // sensibilidade
int thresholdMax[numPads] = {600, 700};   // força máxima
int cooldown[numPads]     = {40, 70};     // ms (hi-hat menor, caixa maior)

void setup() {
  Serial.begin(115200);
}

void loop() {
  for (int i = 0; i < numPads; i++) {

    leituraAtual[i] = analogRead(pads[i]);
    int impacto = abs(leituraAtual[i] - leituraAnterior[i]);

    unsigned long now = millis();

    if (impacto > thresholdMin[i] && (now - lastTriggerTime[i]) > cooldown[i]) {

      int nivel = map(impacto, thresholdMin[i], thresholdMax[i], 0, 4);
      nivel = constrain(nivel, 0, 4);

      // Envio padrão
      Serial.print("P");
      Serial.print(i);   // P0 = A0 | P1 = A1
      Serial.print(":");
      Serial.println(nivel);

      lastTriggerTime[i] = now;
    }

    leituraAnterior[i] = leituraAtual[i];
  }
}