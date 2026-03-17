# AI 주가 예측 앱

LSTM 딥러닝 모델과 Yahoo Finance 데이터를 사용한 주가 예측 웹 애플리케이션입니다.

## 기술 스택

- **백엔드**: Node.js + Express (API 서버)
- **ML 서비스**: Python + Flask + TensorFlow/Keras (LSTM 모델)
- **데이터 소스**: Yahoo Finance (yfinance)
- **프론트엔드**: Vanilla JS + Chart.js

## 아키텍처

```
사용자 브라우저
      │
      ▼
Express 서버 (port 3000)
      │
      ▼
Python ML 서비스 (port 5001)
   ├── yfinance (데이터 수집)
   └── LSTM 모델 (TensorFlow/Keras)
```

## 설치 및 실행

### 1. Python 의존성 설치
```bash
pip install -r python/requirements.txt
```

### 2. Node.js 의존성 설치
```bash
npm install
```

### 3. 앱 실행
```bash
npm start
```

브라우저에서 `http://localhost:3000` 접속

## 주요 기능

- **실시간 주가 데이터**: Yahoo Finance API로 한국/미국 주식 모두 지원
- **LSTM 예측**: 2년 데이터로 모델 학습 후 최대 90일 예측
- **시각화**: Chart.js로 실제 주가 + 테스트 예측 + 미래 예측 그래프
- **성능 지표**: MAE, RMSE, MAPE 제공
- **인기 종목**: 삼성전자, Apple, Tesla 등 빠른 선택

## 지원 종목

| 종목 | 코드 |
|------|------|
| Apple | AAPL |
| Tesla | TSLA |
| Google | GOOGL |
| Microsoft | MSFT |
| NVIDIA | NVDA |
| 삼성전자 | 005930.KS |
| SK하이닉스 | 000660.KS |
| NAVER | 035420.KS |

## 주의사항

> ⚠️ 본 애플리케이션의 예측 결과는 참고용이며, 실제 투자 결정에 사용하지 마세요.
> 주식 시장은 다양한 외부 요인에 의해 예측과 다르게 움직일 수 있습니다.

## LSTM 모델 구조

```
LSTM(50) → Dropout(0.2)
LSTM(50) → Dropout(0.2)
LSTM(50) → Dropout(0.2)
Dense(25)
Dense(1)
```

- 학습 데이터: 2년치 일별 종가
- 시퀀스 길이 (lookback): 60일
- 학습 에포크: 20
- 최적화: Adam, MSE Loss
