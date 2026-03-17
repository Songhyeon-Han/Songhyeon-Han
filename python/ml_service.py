"""
Stock Prediction ML Service
LSTM 모델을 사용하여 주가를 예측하는 Flask 마이크로서비스
"""

from flask import Flask, jsonify, request
from flask_cors import CORS
import yfinance as yf
import numpy as np
import pandas as pd
from sklearn.preprocessing import MinMaxScaler
import tensorflow as tf
from tensorflow.keras.models import Sequential
from tensorflow.keras.layers import LSTM, Dense, Dropout
import json
import warnings
warnings.filterwarnings('ignore')

app = Flask(__name__)
CORS(app)

# 전역 캐시 (모델 재사용)
model_cache = {}

def fetch_stock_data(ticker, period='2y'):
    """yfinance로 주가 데이터 가져오기"""
    stock = yf.Ticker(ticker)
    df = stock.history(period=period)
    if df.empty:
        raise ValueError(f"No data found for ticker: {ticker}")
    df = df[['Close', 'Volume', 'High', 'Low', 'Open']].dropna()
    return df

def get_stock_info(ticker):
    """주식 기본 정보 가져오기"""
    stock = yf.Ticker(ticker)
    info = stock.info
    return {
        'name': info.get('longName', ticker),
        'currency': info.get('currency', 'USD'),
        'exchange': info.get('exchange', 'N/A'),
        'sector': info.get('sector', 'N/A'),
        'marketCap': info.get('marketCap', 0),
        'currentPrice': info.get('currentPrice', info.get('regularMarketPrice', 0)),
        'previousClose': info.get('previousClose', 0),
        'fiftyTwoWeekHigh': info.get('fiftyTwoWeekHigh', 0),
        'fiftyTwoWeekLow': info.get('fiftyTwoWeekLow', 0),
    }

def prepare_data(df, lookback=60):
    """LSTM 학습용 데이터 준비"""
    scaler = MinMaxScaler(feature_range=(0, 1))
    close_prices = df['Close'].values.reshape(-1, 1)
    scaled_data = scaler.fit_transform(close_prices)

    X, y = [], []
    for i in range(lookback, len(scaled_data)):
        X.append(scaled_data[i - lookback:i, 0])
        y.append(scaled_data[i, 0])

    X, y = np.array(X), np.array(y)
    X = np.reshape(X, (X.shape[0], X.shape[1], 1))
    return X, y, scaler, scaled_data

def build_lstm_model(lookback=60):
    """LSTM 모델 구축"""
    model = Sequential([
        LSTM(units=50, return_sequences=True, input_shape=(lookback, 1)),
        Dropout(0.2),
        LSTM(units=50, return_sequences=True),
        Dropout(0.2),
        LSTM(units=50, return_sequences=False),
        Dropout(0.2),
        Dense(units=25),
        Dense(units=1)
    ])
    model.compile(optimizer='adam', loss='mean_squared_error')
    return model

def predict_future(model, scaler, scaled_data, lookback=60, future_days=30):
    """미래 주가 예측"""
    last_sequence = scaled_data[-lookback:].reshape(1, lookback, 1)
    predictions = []

    current_seq = last_sequence.copy()
    for _ in range(future_days):
        pred = model.predict(current_seq, verbose=0)
        predictions.append(pred[0, 0])
        current_seq = np.roll(current_seq, -1, axis=1)
        current_seq[0, -1, 0] = pred[0, 0]

    predictions = scaler.inverse_transform(np.array(predictions).reshape(-1, 1))
    return predictions.flatten().tolist()

def calculate_metrics(actual, predicted):
    """예측 성능 지표 계산"""
    actual = np.array(actual)
    predicted = np.array(predicted)
    mae = np.mean(np.abs(actual - predicted))
    rmse = np.sqrt(np.mean((actual - predicted) ** 2))
    mape = np.mean(np.abs((actual - predicted) / actual)) * 100
    return {
        'mae': round(float(mae), 4),
        'rmse': round(float(rmse), 4),
        'mape': round(float(mape), 2)
    }

@app.route('/health', methods=['GET'])
def health():
    return jsonify({'status': 'healthy', 'service': 'stock-prediction-ml'})

@app.route('/stock/info', methods=['GET'])
def stock_info():
    ticker = request.args.get('ticker', 'AAPL')
    try:
        info = get_stock_info(ticker)
        return jsonify({'success': True, 'data': info})
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)}), 400

@app.route('/stock/history', methods=['GET'])
def stock_history():
    ticker = request.args.get('ticker', 'AAPL')
    period = request.args.get('period', '1y')
    try:
        df = fetch_stock_data(ticker, period)
        history = []
        for date, row in df.iterrows():
            history.append({
                'date': date.strftime('%Y-%m-%d'),
                'close': round(float(row['Close']), 2),
                'open': round(float(row['Open']), 2),
                'high': round(float(row['High']), 2),
                'low': round(float(row['Low']), 2),
                'volume': int(row['Volume'])
            })
        return jsonify({'success': True, 'data': history, 'ticker': ticker})
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)}), 400

@app.route('/predict', methods=['POST'])
def predict():
    data = request.get_json()
    ticker = data.get('ticker', 'AAPL')
    future_days = min(int(data.get('futureDays', 30)), 90)
    lookback = 60

    try:
        print(f"[ML] Fetching data for {ticker}...")
        df = fetch_stock_data(ticker, period='2y')
        X, y, scaler, scaled_data = prepare_data(df, lookback)

        # 학습/테스트 분할 (80/20)
        split = int(len(X) * 0.8)
        X_train, X_test = X[:split], X[split:]
        y_train, y_test = y[:split], y[split:]

        print(f"[ML] Training LSTM model for {ticker}...")
        model = build_lstm_model(lookback)
        model.fit(X_train, y_train, epochs=20, batch_size=32, verbose=0,
                  validation_split=0.1)

        # 테스트 예측
        test_predictions = model.predict(X_test, verbose=0)
        test_predictions = scaler.inverse_transform(test_predictions).flatten()
        actual_test = scaler.inverse_transform(y_test.reshape(-1, 1)).flatten()

        # 미래 예측
        print(f"[ML] Predicting future {future_days} days...")
        future_predictions = predict_future(model, scaler, scaled_data, lookback, future_days)

        # 날짜 생성
        last_date = df.index[-1]
        future_dates = pd.date_range(start=last_date + pd.Timedelta(days=1),
                                      periods=future_days, freq='B')

        # 최근 실제 데이터 (90일)
        recent_df = df.tail(90)
        historical = [
            {'date': d.strftime('%Y-%m-%d'), 'price': round(float(p), 2)}
            for d, p in zip(recent_df.index, recent_df['Close'])
        ]

        # 테스트 예측 데이터
        test_start_idx = len(df) - len(actual_test)
        test_dates = df.index[test_start_idx + lookback:]
        test_data = [
            {'date': d.strftime('%Y-%m-%d'), 'price': round(float(p), 2)}
            for d, p in zip(test_dates[:len(test_predictions)], test_predictions)
        ]

        # 미래 예측 데이터
        future_data = [
            {'date': d.strftime('%Y-%m-%d'), 'price': round(float(p), 2)}
            for d, p in zip(future_dates, future_predictions)
        ]

        metrics = calculate_metrics(actual_test[:len(test_predictions)], test_predictions)

        current_price = float(df['Close'].iloc[-1])
        predicted_price = future_predictions[-1] if future_predictions else current_price
        price_change = predicted_price - current_price
        price_change_pct = (price_change / current_price) * 100

        return jsonify({
            'success': True,
            'ticker': ticker,
            'currentPrice': round(current_price, 2),
            'predictedPrice': round(predicted_price, 2),
            'priceChange': round(price_change, 2),
            'priceChangePct': round(price_change_pct, 2),
            'historical': historical,
            'testPredictions': test_data,
            'futurePredictions': future_data,
            'metrics': metrics,
            'futureDays': future_days
        })

    except Exception as e:
        import traceback
        traceback.print_exc()
        return jsonify({'success': False, 'error': str(e)}), 500

if __name__ == '__main__':
    print("Starting Stock Prediction ML Service on port 5001...")
    app.run(host='0.0.0.0', port=5001, debug=False)
