//
//  ContentView.swift
//  IrisPrediction
//
//  Created by Jimmy Kueh on 13/11/2025.
//

import SwiftUI

struct ContentView: View {
    
    private let labels = ["Sepal length:", "Sepal width:", "Petal length:", "Petal width:"]
    private let predictionLabels = ["Iris-setosa(0)", "Iris-versicolor(1)", "Iris-virginica(2)"];
    
    @State private var inputs = ["", "", "", ""]
    @State private var predictionText = "Prediction output: None"
    
    private let serialPort = SerialPort(portName: "/dev/cu.usbmodem113303", baudRate: 115200, timeout: 2)
    
    var body: some View {
        VStack {
            Text("Input")
            ForEach(0..<labels.count, id: \.self) { i in
                HStack {
                    Text(labels[i]).frame(width: 100, alignment: .leading)
                    TextField("in cm", text: $inputs[i])
                        .onChange(of: inputs[i]) {
                            inputs[i] = filterNumberInput(inputs[i])
                        }
                }
            }
            Button {
                prediction()
            } label: {
                Text("Predict")
            }
            Text(predictionText).frame(maxWidth: .infinity, alignment: .leading)
            
        }
        .padding()
        .onAppear {
            _ = serialPort.open()
        }
        .onDisappear {
            serialPort.close()
        }
    }
    
    
    func prediction() {
        let resultString = "Predict(\(inputs[0]),\(inputs[1]),\(inputs[2]),\(inputs[3]))\n"
        print(resultString)
        _ = serialPort.write(resultString)
        
        let response = serialPort.readLine() ?? "No response"
        print(response)
        if response.hasPrefix("Predict(okay"){
            if let commaIndex = response.lastIndex(of: ","),
               let closeIndex = response.lastIndex(of: ")") {
                let numberString = response[response.index(after: commaIndex)..<closeIndex]
                if let number = Int(numberString.trimmingCharacters(in: .whitespaces)) {
                    predictionText = "Prediction output: \(predictionLabels[number])"
                }
            }
        }
        
    }
    
    func filterNumberInput(_ value: String) -> String {
        var filtered = value.filter { "0123456789.".contains($0) }
        let dotCount = filtered.filter { $0 == "." }.count
        if dotCount > 1 {
            let firstDotIndex = filtered.firstIndex(of: ".")!
            let beforeDot = filtered[..<filtered.index(after: firstDotIndex)]
            let afterDot = filtered[filtered.index(after: firstDotIndex)...].replacingOccurrences(of: ".", with: "")
            filtered = String(beforeDot + afterDot)
        }
        return filtered
    }
}

#Preview {
    ContentView()
}
