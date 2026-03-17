import socket
import struct
import json
import matplotlib.pyplot as plt
import numpy as np
import select

# Global variables for the persistent connection and state.
global_socket = None
graph_state = None
available_cards = None
card_boxes = []  # list of bounding boxes for card selection

# -------------------- Communication Functions --------------------

def receive_graph_state_and_socket(host="localhost", port=8080):
    """Establishes a connection to the server, receives the initial update,
    and returns the parsed JSON state and the open socket."""
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.connect((host, port))
    # Receive the initial message (length-prefixed)
    msg_size_data = s.recv(4)
    if not msg_size_data:
        raise RuntimeError("Failed to receive message size")
    msg_size = struct.unpack("!I", msg_size_data)[0]
    data = b""
    while len(data) < msg_size:
        chunk = s.recv(msg_size - len(data))
        if not chunk:
            raise RuntimeError("Connection closed while receiving data")
        data += chunk
    return json.loads(data.decode()), s

def receive_update(s):
    """Polls the socket (non-blocking) for an update.
    Returns a JSON object if data is available; otherwise, returns None."""
    ready, _, _ = select.select([s], [], [], 0)  # 0 sec timeout
    if not ready:
        return None
    try:
        # Read 4 bytes for the message size.
        msg_size_data = s.recv(4)
        if not msg_size_data:
            return None
        msg_size = struct.unpack("!I", msg_size_data)[0]
        data = b""
        while len(data) < msg_size:
            chunk = s.recv(msg_size - len(data))
            if not chunk:
                break
            data += chunk
        if len(data) < msg_size:
            return None
        return json.loads(data.decode())
    except Exception as e:
        print("Error receiving update:", e)
        return None

def send_card_selection(card, s):
    """Sends the selected card (as JSON) over the persistent socket.
    The card should be a dictionary containing at least a "type" key,
    and optionally a "color" key."""
    card_type = card["type"]
    card_color = card.get("color", "black")
    message = json.dumps({"selectedCard": card_type, "color": card_color})
    msg_bytes = message.encode()
    msg_size = struct.pack("!I", len(msg_bytes))
    try:
        s.sendall(msg_size)
        s.sendall(msg_bytes)
        print(f"Sent card selection: type={card_type}, color={card_color}")
    except Exception as e:
        print("Error sending card selection:", e)
    # Do not close the socket—keep the connection open.

# -------------------- UI Drawing Functions --------------------

def extract_nodes_from_edges(graph_state):
    """Extracts a unique set of nodes from graph_state['graph'] edges."""
    graph_json = graph_state["graph"]
    nodes = []
    seen = set()
    for edge in graph_json.get("edges", []):
        for key in ["from", "to"]:
            node = edge.get(key, {})
            pos = node.get("position", {})
            x = pos.get("x", 0)
            y = pos.get("y", 0)
            cardType = node.get("cardType", "UNKNOWN")
            isTourist = node.get("isTourist", False)
            color = node.get("color", "black")
            if color.lower() == "none":
                color = "black"
            node_key = (x, y, cardType, isTourist)
            if node_key not in seen:
                seen.add(node_key)
                nodes.append({
                    "position": {"x": x, "y": y},
                    "cardType": cardType,
                    "isTourist": isTourist,
                    "color": color
                })
    return nodes

def draw_boundaries(ax):
    ax.plot([-0.5, -0.5], [-0.5, 9.7], "k-")
    ax.plot([-0.5, 9.5], [-0.5, -0.5], "k-")
    ax.plot([9.5, 9.5], [9.7, -0.5], "k-")
    ax.plot([9.5, -0.5], [9.7, 9.7], "k-")
    ax.plot([-0.5, 0.5], [8.5, 8.5], "k-")
    ax.plot([0.5, 0.5], [8.5, 9.7], "k-")
    ax.plot([9.5, 8.5], [8.5, 8.5], "k-")
    ax.plot([8.5, 8.5], [8.5, 9.7], "k-")
    ax.plot([-0.5, 0.5], [0.5, 0.5], "k-")
    ax.plot([0.5, 0.5], [0.5, -0.5], "k-")
    ax.plot([9.5, 8.5], [0.5, 0.5], "k-")
    ax.plot([8.5, 8.5], [0.5, -0.5], "k-")
    ax.plot([-0.5, 9.5], [6.5, 6.5], "k-")
    ax.plot([-0.5, 9.5], [2.5, 2.5], "k-")
    ax.plot([2.5, 2.5], [-0.5, 9.7], "k-")
    ax.plot([6.5, 6.5], [-0.5, 9.7], "k-")

def draw_river(ax):
    def river(x):
        if -0.5 <= x <= 2:
            return 5.5
        elif 2 < x <= 4:
            return 7.5 - x
        elif 4 < x <= 5:
            return 3.5
        elif 5 < x <= 6:
            return x - 1.5
        elif 6 < x <= 9.5:
            return 4.5
        else:
            return None
    x_river = np.linspace(-0.5, 9.5, 1000)
    y_river = np.array([river(x) for x in x_river])
    ax.plot(x_river, y_river, "b-")

def draw_edges(graph_state, ax):
    graph_json = graph_state["graph"]
    for edge in graph_json.get("edges", []):
        from_node = edge.get("from", {})
        to_node = edge.get("to", {})
        from_pos = from_node.get("position", {})
        to_pos = to_node.get("position", {})
        x_values = [from_pos.get("x", 0), to_pos.get("x", 0)]
        y_values = [from_pos.get("y", 0), to_pos.get("y", 0)]
        color = edge.get("pencilColor", "black")
        if color.lower() == "none":
            color = "black"
        line_width = 0.2 if color == "black" else 0.8
        ax.plot(x_values, y_values, color=color, linestyle="--", linewidth=line_width)

def draw_nodes(nodes, ax):
    print("Number of nodes:", len(nodes))
    for node in nodes:
        card_type = node.get("cardType", "UNKNOWN")
        is_tourist = node.get("isTourist", False)
        color = node.get("color", "black")
        if card_type == "CIRCLE":
            icon = "●" if is_tourist or color != "black" else "○"
        elif card_type == "SQUARE":
            icon = "■" if is_tourist or color != "black" else "□"
        elif card_type == "TRIANGLE":
            icon = "▲" if is_tourist or color != "black" else "△"
        elif card_type == "PENTAGON":
            icon = "✪" if is_tourist or color != "black" else "⬠"
        else:
            icon = "?"
        pos = node.get("position", {})
        x = pos.get("x", 0)
        y = pos.get("y", 0)
        ax.text(x, y - 0.08, icon, fontsize=12, color=color, ha="center", fontweight="normal")

def draw_cards(ax, cards):
    global card_boxes
    card_boxes = []  # reset bounding boxes
    y_center = -1.5
    spacing = 9 / (len(cards) - 1) if len(cards) > 1 else 0
    for i, card in enumerate(cards):
        x = i * spacing
        icon = card["icon"]
        color = card.get("color", "blue")
        ax.text(x, y_center, icon, fontsize=16, color=color,
                ha="center", va="center", fontweight="bold")
        box = (x - 0.4, x + 0.4, y_center - 0.4, y_center + 0.4, card)
        card_boxes.append(box)

def on_click(event):
    if event.inaxes is None:
        return
    x, y = event.xdata, event.ydata
    for box in card_boxes:
        x_min, x_max, y_min, y_max, card = box
        if x_min <= x <= x_max and y_min <= y <= y_max:
            print(f"Selected card: {card}")
            send_card_selection(card, global_socket)
            break

def update_ui():
    nodes = extract_nodes_from_edges(graph_state)
    ax.cla()
    ax.set_xlim(-1, 10)
    ax.set_ylim(-2.5, 10)
    draw_boundaries(ax)
    draw_river(ax)
    draw_edges(graph_state, ax)
    draw_nodes(nodes, ax)
    draw_cards(ax, available_cards)
    ax.set_xticks([])
    ax.set_yticks([])
    ax.axis("off")
    fig.canvas.draw_idle()

def check_for_update():
    global graph_state, available_cards
    update = receive_update(global_socket)
    if update is not None:
        graph_state = update
        available_cards = update.get("cards", [])
        update_ui()
    # Restart the timer
    timer = fig.canvas.new_timer(interval=200)
    timer.add_callback(check_for_update)
    timer.start()

# -------------------- Main --------------------

if __name__ == "__main__":
    # Connect to the server and receive the initial graph state.
    graph_state, sock = receive_graph_state_and_socket()
    global_socket = sock
    available_cards = graph_state.get("cards", [])
    
    # First, send a list of colors.
    colors_list = ["blue", "green", "red", "purple"]
    message = json.dumps({"colors": colors_list})
    msg_bytes = message.encode()
    msg_size = struct.pack("!I", len(msg_bytes))
    global_socket.sendall(msg_size)
    global_socket.sendall(msg_bytes)
    print(f"Sent colors list: {colors_list}")
    
    fig, ax = plt.subplots(figsize=(8, 10))
    ax.set_xlim(-1, 10)
    ax.set_ylim(-2.5, 10)
    draw_boundaries(ax)
    draw_river(ax)
    draw_edges(graph_state, ax)
    draw_nodes(extract_nodes_from_edges(graph_state), ax)
    draw_cards(ax, available_cards)
    ax.set_xticks([])
    ax.set_yticks([])
    ax.axis("off")
    
    fig.canvas.mpl_connect("button_press_event", on_click)
    
    timer = fig.canvas.new_timer(interval=200)
    timer.add_callback(check_for_update)
    timer.start()
    
    plt.show()
    global_socket.close()